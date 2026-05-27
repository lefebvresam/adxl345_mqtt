# 09 — Applied steps on the actual Pi (`sam@192.168.10.10`)

This file records what was actually applied on the target Pi during this session.

## Detected baseline
- Hostname: `pi`
- OS: Debian 12 (Bookworm)
- Uplink: `eth0` on `192.168.10.10/24`
- AP interface: `wlan0`
- Network manager state: `NetworkManager=active`, `dhcpcd=inactive`

## Applied AP values
- SSID: `PiVives`
- WPA2 passphrase: `[REDACTED]`
- Country code: `BE`
- AP subnet: `192.168.50.0/24`

## Changes applied

1) Installed packages:
- `hostapd`
- `dnsmasq`
- `nftables` (already present, kept as NAT backend)

2) Configured Wi-Fi AP:
- Wrote `/etc/hostapd/hostapd.conf` with SSID, country, WPA2, channel 6.
- Set `/etc/default/hostapd` to:
  - `DAEMON_CONF=/etc/hostapd/hostapd.conf`

3) Configured DHCP/DNS for IoT clients:
- Wrote `/etc/dnsmasq.d/iot-ap.conf` with:
  - DHCP range `192.168.50.50-192.168.50.200`
  - Router/DNS option `192.168.50.1`
  - Upstream DNS `1.1.1.1`, `8.8.8.8`

4) Because NetworkManager is active, used unmanaged+service approach:
- Wrote `/etc/NetworkManager/conf.d/99-unmanaged-wlan0.conf` to keep NM from controlling `wlan0`.
- Added `/usr/local/sbin/ap-wlan-setup.sh` to force:
  - `wlan0 up`
  - `192.168.50.1/24` on `wlan0`
- Added and enabled `ap-wlan-setup.service`.

5) Enabled forwarding and NAT:
- Wrote `/etc/sysctl.d/99-iot-ap.conf` with `net.ipv4.ip_forward=1`.
- Applied runtime forwarding.
- Replaced `/etc/nftables.conf` with AP NAT/forward rules:
  - forward allow: `wlan0 -> eth0` + established return
  - NAT masquerade on `eth0`

6) Enabled services:
- `ap-wlan-setup`
- `hostapd`
- `dnsmasq`
- `nftables`

## Final verification snapshot
- `hostapd`: active
- `dnsmasq`: active
- `nftables`: active
- `ap-wlan-setup`: active
- `wlan0`: `192.168.50.1/24`, type `AP`, SSID `PiVives`, channel 6
- `net.ipv4.ip_forward`: `1`
- nftables ruleset contains forward + masquerade as expected
