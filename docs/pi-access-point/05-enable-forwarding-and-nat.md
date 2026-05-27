# 05 — Enable IP forwarding + NAT (IoT → internet via `eth0`)

In NAT/router mode, the Pi forwards packets from `wlan0` (IoT subnet) out via `eth0` (uplink), and “masquerades” (NATs) them so return traffic works.

## 1) Enable IPv4 forwarding

Enable immediately:

```bash
sudo sysctl -w net.ipv4.ip_forward=1
```

Persist across reboots:

```bash
sudo tee /etc/sysctl.d/99-iot-ap.conf > /dev/null <<'EOF'
net.ipv4.ip_forward=1
EOF
sudo sysctl --system
```

## 2) Configure NAT (choose nftables OR iptables)

Check if `nft` is available:

```bash
command -v nft && sudo nft --version
```

If `nft` exists, prefer **Option A**. Otherwise use **Option B**.

## Option A — NAT using `nftables` (recommended on Debian 12 / Bookworm)

Create `/etc/nftables.conf` (or merge these rules into your existing file if you already use nftables):

```bash
sudo cp /etc/nftables.conf /etc/nftables.conf.bak.$(date +%F-%H%M%S) 2>/dev/null || true
sudo tee /etc/nftables.conf > /dev/null <<'EOF'
#!/usr/sbin/nft -f

flush ruleset

table inet filter {
  chain input {
    type filter hook input priority 0;
    policy accept;
  }

  chain forward {
    type filter hook forward priority 0;
    policy drop;

    # Allow established/related traffic back in
    ct state established,related accept

    # Allow IoT clients to go out to uplink
    iif "wlan0" oif "eth0" accept
  }
}

table ip nat {
  chain postrouting {
    type nat hook postrouting priority 100;
    oif "eth0" masquerade
  }
}
EOF
```

Apply and enable at boot:

```bash
sudo systemctl enable --now nftables
sudo nft list ruleset
```

## Option B — NAT using `iptables` (common on Debian 11 / Bullseye)

Apply rules now:

```bash
sudo iptables -t nat -A POSTROUTING -o eth0 -j MASQUERADE
sudo iptables -A FORWARD -i eth0 -o wlan0 -m state --state RELATED,ESTABLISHED -j ACCEPT
sudo iptables -A FORWARD -i wlan0 -o eth0 -j ACCEPT
```

Persist across reboot (install helper package):

```bash
sudo apt install -y iptables-persistent
sudo netfilter-persistent save
sudo systemctl enable --now netfilter-persistent
```

## 3) Confirm forwarding is working at the kernel level

```bash
sysctl net.ipv4.ip_forward
```

Expected:

```text
net.ipv4.ip_forward = 1
```

