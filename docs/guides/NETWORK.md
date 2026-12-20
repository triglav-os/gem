# Network settings

**Network** sets up wired and Wi-Fi connections. Open it with
**Options › Network…** on the Desktop, or run `bin/apps/network` (installed
as `network`).

## Requirements

Network does not configure interfaces itself. It drives
[NetworkManager](https://networkmanager.dev/) through the `nmcli` command:

- NetworkManager must be running and `nmcli` must be on `PATH`. Without it,
  Network says so and offers only Close.
- NetworkManager decides what the GEM user may change, normally through
  polkit. When a request is refused, Network shows NetworkManager's message,
  for example "Not authorized to control networking".

### Hosted Docker sessions

The development image includes `nmcli`. By default Docker sessions have no
access to the host's NetworkManager, so Wired and Wi-Fi are disabled. To
manage the host's connections, install `xdg-dbus-proxy` on the Linux host
and start a fresh session from the checkout with NetworkManager running.

```sh
make stop
GEM_HOST_NETWORK=1 make run
```

For F5, set `GEM_HOST_NETWORK=1` in the environment that starts VS Code.
Run `make stop` before changing the setting. A new session without the
variable restores isolation. If the Wi-Fi tab says the radio is off, the
tab is working and **Wi-Fi radio** controls the host radio.

Use this option only for trusted sessions. The proxy allows **every process
in the interactive container** to call NetworkManager with the host user's
permissions. Applying settings or disconnecting can interrupt the host's
connection. The proxy lasts until the container stops, including after the
Desktop window closes. Build and test containers never receive this access.

## Using it

Choose **Wired** or **Wi-Fi** at the top. **Device** shows the selected
device, its state and its connection profile. Click it to step to the next
device of that type, or Shift-click to step back.

### Wired

![Wired DHCP settings for a sample Ethernet connection](../images/screenshots/wired-v1.1.0.png)

- **IPv4** switches between *Automatic (DHCP)* and *Manual*.
- In Manual, click **Address** for an address with a prefix
  (`192.168.1.10/24`) and **Gateway** for the gateway.
- **DNS servers** takes up to three IPv4 addresses, separated by spaces or
  commas. Leave it empty to use the servers from DHCP.
- **Apply** writes the settings to the device's connection profile and
  activates it. A device without a profile is first connected, which makes
  NetworkManager create one.

### Wi-Fi

![Wi-Fi selection with example network names and signal levels](../images/screenshots/wifi-v1.1.0.png)

- **Wi-Fi radio** turns the radio on or off. **Scan** asks for a fresh scan.
- Networks are listed with the one in use (`*`) first, then by signal. A name
  seen from several access points is listed once. **More networks** shows the
  next page.
- Select a network and press **Connect**:
  - An open network is joined at once.
  - A WPA, WPA2 or WPA3 personal network asks for its password, which is drawn as
    `*`. Leave it empty to use the password of a network joined before.
- The first time, Network saves a connection profile named after the network.
  If that first connection fails, for example because of a wrong password,
  the new profile is deleted again.
- **Disconnect** disconnects the selected device, wired or Wi-Fi.

## How passwords are handled

- The password is never placed on a command line, where other processes
  could read it. Network writes it to a pipe that `nmcli` reads as
  `passwd-file /dev/fd/3`, and then clears its own copies.
- NetworkManager stores the password with the connection profile, as it does
  for passwords entered in other NetworkManager clients.

## Limits

- Only WPA/WPA2/WPA3 personal and open networks are supported. WEP and
  enterprise (802.1X) networks are listed as *Not supported*.
- Hidden networks cannot be joined, because only scanned names are listed.
- Only IPv4 is configured, and only the first address of a profile is shown
  or changed.
- While a request runs (up to a minute when joining a network), the window
  shows a busy pointer and does not respond.
