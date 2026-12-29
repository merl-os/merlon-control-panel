# Shared folders

Shares a folder with other computers as Windows does: **Share on the Network…** in its menu, the name that they see, and who can open it. They are the accounts
and the groups of this computer, with their usual password. There are no Samba users to create.

```sh
sharectl add media /mnt/storage/media       # at first, only you can open it
sharectl grant media @family --read         # a person, a @group or everyone
sharectl grant media alberto --write
sharectl revoke media @family
sharectl remove media                       # its files stay

sharectl list                               # the shared folders and who can open them
sharectl users                              # the people, and whether they can already sign in from others
sharectl sessions                           # who has one open now
sharectl status                             # whether everything it needs is running
sharectl network list                       # those that are connected or allowed
sharectl network allow [Office]             # one that is connected now, or all of them
sharectl network block [Office]             # also one where you are not now
sharectl reload                             # apply everything again, if something was changed by hand
```

`sharectl` runs without `sudo`: it asks for the password when it is needed, also over SSH. Groups are those of the system (`groupadd family`,
`usermod -aG family maria`).

## Pieces

| Folder | What it is |
| --- | --- |
| `service/` | `plasmacenter-sharingd`, the only one that changes anything: `org.plasmacenter.Sharing` in the system bus |
| `pam/` | The module that tells it the passwords |
| `dialog/`, `action/` | The window, and its entry in the menu of Dolphin |
| `sharectl/` | The command, in Rust, with crates from Fedora packages because it is built without network |
| `data/` | systemd, D-Bus, polkit and SELinux |

The service starts when somebody asks for it, and with the computer only while there is something shared. What is asked is kept in
`/var/lib/plasmacenter-sharing/state.json`; `Sharing::apply()` leaves the system as it says, and can be repeated at any time.

## The password

Windows never sends the password: it proves that it knows its NT hash. Linux keeps another one (yescrypt), and one cannot be made from the other. So Samba needs
a copy of its own, which can only be made while somebody types the password:

- `pam_plasmacenter_sharing.so` is in `postlogin`, which every sign-in goes through: the login screen, the lock screen, SSH, `passwd` and polkit. It sends the
  password to the service through a socket, only for the accounts that the service waits for, and never makes the sign-in wait or fail.
- The service checks it against `/etc/shadow` before giving it to Samba. That of whoever shares is the one they type to allow it, so it works right away. **Everybody
  else has to sign in or unlock the screen once** in this computer after they are given access.
- If the password changes without passing through there, as from the users page of the settings, the old one stops working in Samba at that moment, and the new one works
  after signing in with it.

The NT hash is weaker: with it, one can enter the shared folders without knowing the password, and finding out the password is much faster than with yescrypt. That is
why it is only kept for the accounts that have access to some folder, in a file that only root can read, and is deleted when they no longer have it. It matters if
somebody takes the disk and it is not encrypted.

Kerberos will do without it: Fedora has [localkdc](https://www.mankier.com/7/localkdc), but Windows cannot use it yet without keeping keys as well.

## What can be reached

- Inside a shared folder, whoever enters acts as the person who shares it (`force user`). Permissions of files do not have to be changed, and nobody reaches
  anything else.
- The whole personal folder, hidden folders and those of the system cannot be shared: writing in `~/.config` or `~/.ssh` is as good as having the account.
- There are no guests: Windows 11 does not accept them either.
- The firewall is only opened to the addresses of the networks that are allowed: at first, those that were connected when the first folder was shared. It is never
  saved in firewalld; the service opens it again when the network changes or the firewall is reloaded. What was already open is left alone.
- NetworkManager says which networks there are: cables and Wi-Fi, but not VPNs, virtual machines or containers. A Wi-Fi is told by its connection. A cable nearly
  always uses the same one, at home and in a hotel, so it is also told by the hardware address of its router, which the kernel knows. Until the router answers, the
  network is not allowed. A new router has to be allowed again. It tells places apart, but does not stop somebody who pretends to be your router: they would
  still need an account and its password.
- In SELinux, `samba_enable_home_dirs` is turned on for folders inside a home, and `samba_export_all_rw` for those of other drives. Only while they are shared.
- If Samba was already in use, its `smb.conf` and its services are left as they were, and only a line that includes ours is added. The password of whoever
  gets access to a folder of ours does become that of the system, also for the folders that were already shared: Samba only has one for each account. Otherwise the homes
  and the printers of the example configuration of Fedora are turned off, because they would be shared too.

## In an image

The package does not change how people sign in. An image has to put the module in `postlogin`, as `scripts/install.sh` of
[merlon-os](https://github.com/merl-os/merlon-os) does, and should remove `kdenetwork-filesharing`, the KDE tab that asks for another password. Without the module,
nobody can enter.
