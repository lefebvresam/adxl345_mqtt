# 08 — Rollback (remove AP configuration)

If you need to undo the AP and return the Pi to its previous networking behavior, follow these steps.

## 1) Stop and disable services

```bash
sudo systemctl disable --now ap-wlan-setup || true
sudo systemctl disable --now hostapd || true
sudo systemctl disable --now dnsmasq || true
```

## 2) Remove or revert `dnsmasq` config

Remove the AP-specific config:

```bash
sudo rm -f /etc/dnsmasq.d/iot-ap.conf
sudo systemctl restart dnsmasq || true
```

If you backed up `/etc/dnsmasq.conf` and edited it, restore from your backup.

## 3) Remove static IP config from `wlan0`

If you used `dhcpcd`:
- Edit `/etc/dhcpcd.conf` and remove the `interface wlan0` block you added.
- Then:

```bash
sudo systemctl restart dhcpcd
```

If you used NetworkManager:
- Revert the connection’s IPv4 method back to automatic (replace `<CONN>`):

```bash
sudo nmcli connection modify "<CONN>" ipv4.method auto ipv4.addresses "" ipv4.gateway "" ipv4.dns ""
sudo nmcli connection up "<CONN>"
```

If you used the unmanaged+service approach:

```bash
sudo rm -f /etc/NetworkManager/conf.d/99-unmanaged-wlan0.conf
sudo rm -f /etc/systemd/system/ap-wlan-setup.service
sudo rm -f /usr/local/sbin/ap-wlan-setup.sh
sudo systemctl daemon-reload
sudo systemctl restart NetworkManager
```

## 4) Disable IP forwarding

Remove the sysctl file:

```bash
sudo rm -f /etc/sysctl.d/99-iot-ap.conf
sudo /sbin/sysctl -w net.ipv4.ip_forward=0
```

## 5) Remove NAT rules

If you used nftables and overwrote `/etc/nftables.conf`, restore from your backup:

```bash
ls -1 /etc/nftables.conf.bak.* 2>/dev/null | tail -n 1
```

Then:

```bash
sudo cp /etc/nftables.conf.bak.<TIMESTAMP> /etc/nftables.conf
sudo systemctl restart nftables
```

If you used iptables (and `iptables-persistent`):

```bash
sudo iptables -t nat -D POSTROUTING -o eth0 -j MASQUERADE || true
sudo iptables -D FORWARD -i eth0 -o wlan0 -m state --state RELATED,ESTABLISHED -j ACCEPT || true
sudo iptables -D FORWARD -i wlan0 -o eth0 -j ACCEPT || true
sudo netfilter-persistent save || true
```

## 6) Reboot (optional)

If anything feels “stuck” (especially Wi‑Fi state), reboot:

```bash
sudo reboot
```

