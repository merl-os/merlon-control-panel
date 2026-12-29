//! What is asked to org.plasmacenter.Sharing, which is who shares the folders.
use crate::l10n::translate as i18nc;
use serde::Serialize;
use serde_json::Value;
use std::collections::{BTreeMap, HashMap};
use std::io::{IsTerminal, Read};
use std::process::{Child, Command, Stdio};
use zbus::blocking::Connection;
use zbus::zvariant::DynamicType;

const NAME: &str = "org.plasmacenter.Sharing";
const PATH: &str = "/org/plasmacenter/Sharing";

/// Person, `@group`, or `*` for everyone → `read` or `write`.
pub type Access = BTreeMap<String, String>;

pub struct Share {
    pub name: String,
    pub path: String,
    pub owner: String,
    pub access: Access,
}

pub struct Service(Connection);

impl Service {
    pub fn connect() -> Result<Self, String> {
        Connection::system()
            .map(Self)
            .map_err(|error| error.to_string())
    }

    fn call<B>(&self, method: &str, body: &B) -> Result<zbus::Message, String>
    where
        B: Serialize + DynamicType,
    {
        self.0
            .call_method(Some(NAME), PATH, Some(NAME), method, body)
            .map_err(|error| match error {
                zbus::Error::MethodError(name, text, _) => {
                    match name.strip_prefix("org.plasmacenter.Sharing.Error.") {
                        Some(code) => explain(code),
                        None => text.unwrap_or_else(|| name.to_string()),
                    }
                }
                other => other.to_string(),
            })
    }

    pub fn ask(&self, method: &str) -> Result<Value, String> {
        self.json(method, &())
    }

    pub fn info(&self, path: &str) -> Result<Value, String> {
        self.json("Info", &(path,))
    }

    fn json<B>(&self, method: &str, body: &B) -> Result<Value, String>
    where
        B: Serialize + DynamicType,
    {
        let reply = self.call(method, body)?;
        let text: String = reply
            .body()
            .deserialize()
            .map_err(|error| error.to_string())?;
        serde_json::from_str(&text).map_err(|error| error.to_string())
    }

    pub fn shares(&self) -> Result<Vec<Share>, String> {
        let shares = self.ask("Shares")?;
        Ok(shares.as_array().into_iter().flatten().map(share).collect())
    }

    pub fn share(&self, path: &str, name: &str, access: &Access) -> Result<(), String> {
        // The password that is about to be typed to allow it is also the one to open the folder.
        self.call("Prepare", &())?;
        let _agent = TerminalAgent::start();
        let access: HashMap<&str, &str> = access
            .iter()
            .map(|(who, what)| (who.as_str(), what.as_str()))
            .collect();
        self.call("Share", &(path, name, access)).map(drop)
    }

    pub fn unshare(&self, path: &str) -> Result<(), String> {
        self.call("Unshare", &(path,)).map(drop)
    }

    pub fn allow_network(&self, id: &str, allowed: bool) -> Result<(), String> {
        let _agent = if allowed {
            TerminalAgent::start()
        } else {
            None
        };
        self.call("AllowNetwork", &(id, allowed)).map(drop)
    }

    pub fn reload(&self) -> Result<(), String> {
        self.call("Reload", &()).map(drop)
    }
}

pub fn text(value: &Value) -> String {
    value.as_str().unwrap_or_default().to_owned()
}

fn share(value: &Value) -> Share {
    let access = value["access"].as_object().into_iter().flatten();
    Share {
        name: text(&value["name"]),
        path: text(&value["path"]),
        owner: text(&value["owner"]),
        access: access
            .map(|(who, what)| (who.clone(), text(what)))
            .collect(),
    }
}

pub fn explain(code: &str) -> String {
    match code {
        "Denied" => i18nc(
            "@info:shell",
            "Nothing has changed: the permission of an administrator is needed.",
            &[],
        ),
        "Name.taken" => i18nc(
            "@info:shell",
            "There is already another shared folder with that name.",
            &[],
        ),
        "Name.reserved" => i18nc(
            "@info:shell",
            "That name is reserved. Choose another one.",
            &[],
        ),
        "Name.empty" | "Name.long" | "Name.characters" => i18nc(
            "@info:shell",
            "That name cannot be used: it is empty, too long or has characters such as / : * or %.",
            &[],
        ),
        "Folder.home" => i18nc(
            "@info:shell",
            "Your whole personal folder cannot be shared, only the folders inside it.",
            &[],
        ),
        "Folder.hidden" => i18nc(
            "@info:shell",
            "Hidden folders cannot be shared: they are where apps keep passwords and settings.",
            &[],
        ),
        "Folder.system" => i18nc(
            "@info:shell",
            "The folders of the system cannot be shared, only those of the people and those of other drives.",
            &[],
        ),
        "Folder.missing" => i18nc(
            "@info:shell",
            "There is no such folder, or you cannot open it.",
            &[],
        ),
        "Folder.characters" => i18nc(
            "@info:shell",
            "The path of the folder has characters that cannot be shared.",
            &[],
        ),
        "Access" => i18nc(
            "@info:shell",
            "There is no such person or group in this computer.",
            &[],
        ),
        "Samba" => i18nc(
            "@info:shell",
            "The service that shares the folders, smb.service, does not start.",
            &[],
        ),
        "Network" => i18nc(
            "@info:shell",
            "This computer is no longer connected to that network.",
            &[],
        ),
        "Router" => i18nc(
            "@info:shell",
            "The router of that network does not answer yet, so it cannot be told from others. Try again in a moment.",
            &[],
        ),
        "Caller" => i18nc(
            "@info:shell",
            "Run it as yourself, without sudo: it asks for the password when it is needed.",
            &[],
        ),
        other => other.to_owned(),
    }
}

/// Who asks for the password if there is no desktop to do it, as over SSH. It ends with this program.
struct TerminalAgent(Child);

impl TerminalAgent {
    fn start() -> Option<Self> {
        if !std::io::stdin().is_terminal() {
            return None;
        }
        let (mut ready, theirs) = std::io::pipe().ok()?;
        // It talks to the terminal directly, so its output is free to tell us that it is ready.
        let child = Command::new("/usr/bin/pkttyagent")
            .args([
                "--fallback",
                "--notify-fd",
                "1",
                "--process",
                &std::process::id().to_string(),
            ])
            .stdout(Stdio::from(theirs))
            .spawn()
            .ok()?;
        let _ = ready.read(&mut [0]);
        Some(Self(child))
    }
}

impl Drop for TerminalAgent {
    fn drop(&mut self) {
        let _ = self.0.kill();
        let _ = self.0.wait();
    }
}
