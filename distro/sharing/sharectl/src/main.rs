//! Shares folders from a terminal, like the window that Dolphin opens:
//!
//! ```text
//! sharectl add media /mnt/storage/media
//! sharectl grant media @family --read
//! sharectl list
//! ```
mod l10n;
mod service;

use clap::{Arg, ArgAction, ArgMatches, Command};
use l10n::translate as i18nc;
use serde_json::Value;
use service::{Access, Service, Share, explain, text};
use std::os::unix::fs::MetadataExt;
use std::process::ExitCode;

fn command() -> Command {
    let name = || {
        Arg::new("name").required(true).help(i18nc(
            "@info:shell",
            "Name that other computers see",
            &[],
        ))
    };
    let who = || {
        Arg::new("who").required(true).help(i18nc(
            "@info:shell",
            "A person, a @group, or everyone",
            &[],
        ))
    };
    let network_name = || {
        Arg::new("network").help(i18nc(
            "@info:shell",
            "Its name, or the address of its router",
            &[],
        ))
    };
    let flag = |id: &'static str, help| Arg::new(id).long(id).action(ArgAction::SetTrue).help(help);
    Command::new("sharectl")
        .version(env!("CARGO_PKG_VERSION"))
        .about(i18nc(
            "@info:shell",
            "Share folders with other computers, with the people of this one",
            &[],
        ))
        .subcommand_required(true)
        .arg_required_else_help(true)
        .subcommands([
            Command::new("add")
                .about(i18nc(
                    "@info:shell",
                    "Share a folder; at first, only you can open it",
                    &[],
                ))
                .arg(name())
                .arg(Arg::new("folder").required(true).help(i18nc(
                    "@info:shell",
                    "Folder to share",
                    &[],
                ))),
            Command::new("grant")
                .about(i18nc(
                    "@info:shell",
                    "Let a person, a @group or everyone open it",
                    &[],
                ))
                .arg(name())
                .arg(who())
                .arg(flag(
                    "read",
                    i18nc(
                        "@info:shell",
                        "They can only view what is inside; it is so if nothing is said",
                        &[],
                    ),
                ))
                .arg(
                    flag("write", i18nc("@info:shell", "They can also edit it", &[]))
                        .conflicts_with("read"),
                ),
            Command::new("revoke")
                .about(i18nc("@info:shell", "Take their access back", &[]))
                .arg(name())
                .arg(who()),
            Command::new("remove")
                .about(i18nc(
                    "@info:shell",
                    "Stop sharing a folder; its files stay",
                    &[],
                ))
                .arg(name()),
            Command::new("network")
                .about(i18nc(
                    "@info:shell",
                    "From which networks the shared folders can be opened",
                    &[],
                ))
                .subcommand_required(true)
                .arg_required_else_help(true)
                .subcommands([
                    Command::new("list").about(i18nc(
                        "@info:shell",
                        "The networks that are connected or allowed",
                        &[],
                    )),
                    Command::new("allow")
                        .about(i18nc(
                            "@info:shell",
                            "Allow a network that is connected now, or all of them",
                            &[],
                        ))
                        .arg(network_name()),
                    Command::new("block")
                        .about(i18nc(
                            "@info:shell",
                            "Block a network, or those that are connected now",
                            &[],
                        ))
                        .arg(network_name()),
                ]),
            Command::new("list").about(i18nc(
                "@info:shell",
                "The shared folders and who can open them",
                &[],
            )),
            Command::new("users").about(i18nc(
                "@info:shell",
                "The people of this computer, and whether they can already sign in from others",
                &[],
            )),
            Command::new("sessions").about(i18nc(
                "@info:shell",
                "Who has a shared folder open now",
                &[],
            )),
            Command::new("status").about(i18nc(
                "@info:shell",
                "Whether everything that sharing needs is running",
                &[],
            )),
            Command::new("reload").about(i18nc(
                "@info:shell",
                "Apply everything again, if something was changed by hand",
                &[],
            )),
        ])
}

fn main() -> ExitCode {
    l10n::init();
    let matches = command().get_matches();
    match run(&matches) {
        Ok(code) => code,
        Err(error) => {
            eprintln!("{error}");
            ExitCode::FAILURE
        }
    }
}

fn run(matches: &ArgMatches) -> Result<ExitCode, String> {
    let (command, arguments) = matches.subcommand().unwrap_or(("", matches));
    let changes_network = arguments
        .subcommand_name()
        .is_some_and(|what| what != "list");
    if (matches!(command, "add" | "grant" | "revoke" | "remove") || changes_network)
        && std::fs::metadata("/proc/self").is_ok_and(|own| own.uid() == 0)
    {
        // It would not be known whose they are.
        return Err(explain("Caller"));
    }
    let service = Service::connect()?;
    match command {
        "list" => list(&service.shares()?),
        "users" => users(&service.info("/")?),
        "sessions" => sessions(&service.ask("Sessions")?),
        "status" => return Ok(status(&service.ask("Status")?)),
        "network" => {
            let status = service.ask("Status")?;
            let networks = status["networks"]
                .as_array()
                .map(Vec::as_slice)
                .unwrap_or_default();
            match arguments.subcommand() {
                Some(("list", _)) | None => list_networks(networks),
                Some((what, chosen)) => {
                    let allow = what == "allow";
                    let named = chosen.get_one::<String>("network").map(String::as_str);
                    for id in networks_to_change(networks, named, allow)? {
                        service.allow_network(&id, allow)?;
                    }
                }
            }
        }
        "reload" => service.reload()?,
        _ => change(&service, command, arguments)?,
    }
    Ok(ExitCode::SUCCESS)
}

fn change(service: &Service, command: &str, arguments: &ArgMatches) -> Result<(), String> {
    let argument = |id: &str| {
        arguments
            .get_one::<String>(id)
            .map(String::as_str)
            .unwrap_or_default()
    };
    let name = argument("name");
    let shares = service.shares()?;
    let share = shares
        .iter()
        .find(|share| share.name.to_lowercase() == name.to_lowercase());

    if command == "add" {
        let folder =
            std::fs::canonicalize(argument("folder")).map_err(|_| explain("Folder.missing"))?;
        let folder = folder
            .to_str()
            .ok_or_else(|| explain("Folder.characters"))?;
        if share.is_some() {
            return Err(explain("Name.taken"));
        }
        if let Some(same) = shares.iter().find(|share| share.path == folder) {
            return Err(i18nc(
                "@info:shell",
                "It is already shared, as “%1”.",
                &[&same.name],
            ));
        }
        return service.share(folder, name, &Access::new());
    }

    let share = share.ok_or_else(|| {
        i18nc(
            "@info:shell",
            "You have no shared folder called “%1”.",
            &[name],
        )
    })?;
    match command {
        "remove" => service.unshare(&share.path),
        "grant" => match granted(
            share,
            argument("who"),
            arguments.get_flag("write"),
            arguments.get_flag("read"),
        )? {
            Some(access) => service.share(&share.path, &share.name, &access),
            None => Ok(()),
        },
        _ => service.share(&share.path, &share.name, &revoked(share, argument("who"))?),
    }
}

/// The ids of the networks to allow or block: the one that is named, by its name or by its router, or those connected now.
fn networks_to_change(
    networks: &[Value],
    named: Option<&str>,
    allow: bool,
) -> Result<Vec<String>, String> {
    let connected = |network: &&Value| network["connected"] == true;
    let chosen: Vec<&Value> = match named {
        None => networks.iter().filter(connected).collect(),
        Some(named) => {
            let is = |value: &Value| {
                !named.is_empty() && text(value).to_lowercase() == named.to_lowercase()
            };
            let of_router: Vec<&Value> = networks.iter().filter(|one| is(&one["router"])).collect();
            let found = if of_router.is_empty() {
                networks.iter().filter(|one| is(&one["name"])).collect()
            } else {
                of_router.clone()
            };
            if found.is_empty() {
                return Err(i18nc(
                    "@info:shell",
                    "There is no network called “%1” that is connected or allowed.",
                    &[named],
                ));
            }
            if of_router.is_empty() && found.len() > 1 {
                return Err(i18nc(
                    "@info:shell",
                    "There are several networks called “%1”. Say which one with the address of its router, from “sharectl network list”.",
                    &[named],
                ));
            }
            found
        }
    };
    if chosen.is_empty() {
        return Err(i18nc(
            "@info:shell",
            "This computer is not connected to any network now.",
            &[],
        ));
    }
    Ok(chosen
        .into_iter()
        .filter(|network| network["allowed"] != allow)
        .map(|network| text(&network["id"]))
        .collect())
}

/// How it is written in the service.
fn key(who: &str) -> &str {
    if who == "everyone" { "*" } else { who }
}

/// The access that a share would have, or nothing if it already is so.
fn granted(share: &Share, who: &str, write: bool, read: bool) -> Result<Option<Access>, String> {
    if who == share.owner {
        return if read {
            Err(i18nc(
                "@info:shell",
                "You share it: you can always edit it.",
                &[],
            ))
        } else {
            Ok(None)
        };
    }
    let mut access = share.access.clone();
    access.insert(
        key(who).to_owned(),
        if write { "write" } else { "read" }.to_owned(),
    );
    Ok((access != share.access).then_some(access))
}

fn revoked(share: &Share, who: &str) -> Result<Access, String> {
    let mut access = share.access.clone();
    match access.remove(key(who)) {
        Some(_) => Ok(access),
        None => Err(i18nc(
            "@info:shell",
            "“%1” had no access of their own to it.",
            &[who],
        )),
    }
}

/// Columns as wide as they need to be.
fn table(rows: &[Vec<String>]) -> String {
    let columns = rows.iter().map(Vec::len).max().unwrap_or(0);
    let width = |column: usize| {
        rows.iter()
            .filter_map(|row| row.get(column))
            .map(|cell| cell.chars().count())
            .max()
            .unwrap_or(0)
    };
    let widths: Vec<usize> = (0..columns).map(width).collect();
    let mut table = String::new();
    for row in rows {
        let line: String = row
            .iter()
            .zip(&widths)
            .map(|(cell, width)| format!("{cell:<width$}   "))
            .collect();
        table.push_str(line.trim_end());
        table.push('\n');
    }
    table
}

fn yes_or_no(yes: &Value) -> String {
    if yes.as_bool() == Some(true) {
        i18nc("@item:intable", "yes", &[])
    } else {
        i18nc("@item:intable", "no", &[])
    }
}

fn list(shares: &[Share]) {
    if shares.is_empty() {
        println!(
            "{}",
            i18nc("@info:shell", "There are no shared folders.", &[])
        );
        return;
    }
    let mut rows = vec![vec![
        i18nc("@title:column", "NAME", &[]),
        i18nc("@title:column", "FOLDER", &[]),
        i18nc("@title:column", "ACCESS", &[]),
    ]];
    for share in shares {
        let mut access = vec![i18nc(
            "@item:intable who shares it",
            "%1 (owner)",
            &[&share.owner],
        )];
        for (who, what) in &share.access {
            let everyone = i18nc("@item:intable", "everyone", &[]);
            let who = if who == "*" { &everyone } else { who };
            access.push(if what == "write" {
                i18nc(
                    "@item:intable a person or a group",
                    "%1 (view and edit)",
                    &[who],
                )
            } else {
                i18nc("@item:intable a person or a group", "%1 (view)", &[who])
            });
        }
        rows.push(vec![
            share.name.clone(),
            share.path.clone(),
            access.join(", "),
        ]);
    }
    print!("{}", table(&rows));
}

fn users(info: &Value) {
    let mut rows = vec![vec![
        i18nc("@title:column", "USER", &[]),
        i18nc("@title:column", "FULL NAME", &[]),
        i18nc("@title:column", "GROUPS", &[]),
        i18nc("@title:column", "PASSWORD", &[]),
    ]];
    for person in info["people"].as_array().into_iter().flatten() {
        let groups = info["groups"].as_array().into_iter().flatten();
        let theirs = groups.filter(|group| {
            group["members"]
                .as_array()
                .is_some_and(|members| members.contains(&person["name"]))
        });
        let groups: Vec<String> = theirs
            .map(|group| format!("@{}", text(&group["name"])))
            .collect();
        let password = match person["state"].as_str() {
            Some("ready") => i18nc("@item:intable state of an account", "ready", &[]),
            Some("nopassword") => i18nc("@item:intable state of an account", "has none", &[]),
            _ => i18nc(
                "@item:intable state of an account",
                "once they have access and sign in here",
                &[],
            ),
        };
        let groups = if groups.is_empty() {
            "-".to_owned()
        } else {
            groups.join(" ")
        };
        rows.push(vec![
            text(&person["name"]),
            text(&person["fullName"]),
            groups,
            password,
        ]);
    }
    print!("{}", table(&rows));
}

fn sessions(sessions: &Value) {
    let sessions = sessions.as_array().map(Vec::as_slice).unwrap_or_default();
    if sessions.is_empty() {
        println!(
            "{}",
            i18nc("@info:shell", "Nobody has a shared folder open.", &[])
        );
        return;
    }
    let mut rows = vec![vec![
        i18nc("@title:column", "NAME", &[]),
        i18nc("@title:column", "USER", &[]),
        i18nc("@title:column", "COMPUTER", &[]),
        i18nc("@title:column", "SINCE", &[]),
    ]];
    for session in sessions {
        // 2026-12-28T23:15:57.123456+01:00
        let since = text(&session["since"])
            .chars()
            .take(19)
            .collect::<String>()
            .replace('T', " ");
        rows.push(vec![
            text(&session["share"]),
            text(&session["user"]),
            text(&session["computer"]),
            since,
        ]);
    }
    print!("{}", table(&rows));
}

fn list_networks(networks: &[Value]) {
    if networks.is_empty() {
        println!(
            "{}",
            i18nc(
                "@info:shell",
                "This computer is not connected to any network now, and none is allowed.",
                &[]
            )
        );
        return;
    }
    let mut rows = vec![vec![
        i18nc("@title:column", "NETWORK", &[]),
        i18nc("@title:column", "TYPE", &[]),
        i18nc("@title:column", "ROUTER", &[]),
        i18nc("@title:column", "CONNECTED", &[]),
        i18nc("@title:column", "ALLOWED", &[]),
    ]];
    for network in networks {
        let cable = network["cable"] == true;
        let router = text(&network["router"]);
        rows.push(vec![
            text(&network["name"]),
            if cable {
                i18nc("@item type of network", "cable", &[])
            } else {
                i18nc("@item type of network", "Wi-Fi", &[])
            },
            if router.is_empty() {
                "-".to_owned()
            } else {
                router
            },
            yes_or_no(&network["connected"]),
            yes_or_no(&network["allowed"]),
        ]);
    }
    print!("{}", table(&rows));
}

fn status(status: &Value) -> ExitCode {
    let shares = status["shares"].as_u64().unwrap_or(0);
    println!(
        "{}",
        i18nc("@info:shell", "Shared folders: %1", &[&shares.to_string()])
    );
    println!(
        "{}",
        i18nc(
            "@info:shell the service that shares the folders",
            "Samba is running: %1",
            &[&yes_or_no(&status["samba"])]
        )
    );
    println!(
        "{}",
        i18nc(
            "@info:shell",
            "Seen in the network of Windows: %1",
            &[&yes_or_no(&status["discovery"])]
        )
    );
    println!(
        "{}",
        i18nc(
            "@info:shell",
            "The firewall is running: %1",
            &[&yes_or_no(&status["firewall"])]
        )
    );
    let networks = status["networks"].as_array().into_iter().flatten();
    for network in networks.filter(|network| network["connected"] == true) {
        let allowed = yes_or_no(&network["allowed"]);
        println!(
            "{}",
            i18nc(
                "@info:shell",
                "Can be opened from the network “%1”: %2",
                &[&text(&network["name"]), &allowed]
            )
        );
    }
    // For scripts: something is shared and cannot be reached.
    if shares > 0 && status["samba"] != true {
        ExitCode::from(3)
    } else {
        ExitCode::SUCCESS
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn media() -> Share {
        let access = Access::from([("@family".to_owned(), "read".to_owned())]);
        Share {
            name: "media".into(),
            path: "/mnt/storage/media".into(),
            owner: "alberto".into(),
            access,
        }
    }

    #[test]
    fn the_commands_are_well_defined() {
        command().debug_assert();
        for line in [
            "add media /mnt/storage/media",
            "grant media @family --read",
            "grant media alberto --write",
            "network allow",
            "network block Casa",
            "network list",
            "list",
            "users",
            "sessions",
            "status",
            "reload",
        ] {
            assert!(
                command()
                    .try_get_matches_from(["sharectl"].into_iter().chain(line.split(' ')))
                    .is_ok(),
                "{line}"
            );
        }
        for line in [
            "add media",
            "grant media",
            "grant media ana --read --write",
            "list media",
            "network",
            "network list Casa",
            "share",
        ] {
            assert!(
                command()
                    .try_get_matches_from(["sharectl"].into_iter().chain(line.split(' ')))
                    .is_err(),
                "{line}"
            );
        }
    }

    #[test]
    fn grants_and_revokes() {
        let media = media();
        assert_eq!(granted(&media, "@family", false, false), Ok(None));
        let access = granted(&media, "everyone", true, false).unwrap().unwrap();
        assert_eq!(access["*"], "write");
        assert_eq!(access["@family"], "read");
        assert_eq!(granted(&media, "alberto", true, false), Ok(None));
        assert!(granted(&media, "alberto", false, true).is_err());
        assert!(revoked(&media, "@family").unwrap().is_empty());
        assert!(revoked(&media, "ana").is_err());
    }

    #[test]
    fn chooses_networks() {
        let network = |id: &str, name: &str, router: &str, connected: bool, allowed: bool| serde_json::json!({"id": id, "name": name, "router": router, "connected": connected, "allowed": allowed});
        let networks = [
            network("1/aa", "Cable", "aa", true, false),
            network("1/bb", "Cable", "bb", false, true),
            network("2", "Casa", "", false, true),
            network("3", "Oficina", "", true, true),
        ];
        let change = |named, allow| networks_to_change(&networks, named, allow);
        assert_eq!(change(None, true).unwrap(), ["1/aa"]);
        assert_eq!(change(None, false).unwrap(), ["3"]);
        assert_eq!(change(Some("casa"), false).unwrap(), ["2"]);
        assert!(change(Some("casa"), true).unwrap().is_empty());
        assert!(change(Some("Cable"), false).is_err());
        assert_eq!(change(Some("BB"), false).unwrap(), ["1/bb"]);
        assert!(change(Some("Hotel"), false).is_err());
        assert!(networks_to_change(&networks[1..3], None, true).is_err());
        assert!(networks_to_change(&[], Some(""), true).is_err());
    }

    #[test]
    fn columns() {
        let rows = [
            vec!["ñandú".to_owned(), "b".to_owned()],
            vec!["a".to_owned(), "c".to_owned()],
        ];
        assert_eq!(table(&rows), "ñandú   b\na       c\n");
    }
}
