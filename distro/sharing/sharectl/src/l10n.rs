//! The texts come from the same catalogue as those of the window, with the functions of glibc.
use std::ffi::{CStr, CString, c_char, c_int};

unsafe extern "C" {
    fn setlocale(category: c_int, locale: *const c_char) -> *mut c_char;
    fn bindtextdomain(domain: *const c_char, folder: *const c_char) -> *mut c_char;
    fn bind_textdomain_codeset(domain: *const c_char, codeset: *const c_char) -> *mut c_char;
    fn dgettext(domain: *const c_char, text: *const c_char) -> *mut c_char;
}

const LC_ALL: c_int = 6;
const DOMAIN: &CStr = c"plasmacenter_sharing";

/// Call it once, before any other thread is started.
pub fn init() {
    // When running from the build directory, translations are not installed yet.
    let built = std::env::current_exe()
        .ok()
        .and_then(|exe| Some(exe.parent()?.join("../locale")));
    let folder = match built {
        Some(folder) if folder.is_dir() => folder,
        _ => "/usr/share/locale".into(),
    };
    let folder = CString::new(folder.to_string_lossy().as_bytes()).unwrap_or_default();
    // SAFETY: the texts end in zero and glibc copies them, and there are no other threads yet.
    unsafe {
        setlocale(LC_ALL, c"".as_ptr());
        bindtextdomain(DOMAIN.as_ptr(), folder.as_ptr());
        bind_textdomain_codeset(DOMAIN.as_ptr(), c"UTF-8".as_ptr());
    }
}

/// The text in the language of the user, with `%1`, `%2`… replaced. `context` helps the translator.
pub fn translate(context: &str, text: &str, arguments: &[&str]) -> String {
    let mut translated = text.to_owned();
    if let Ok(key) = CString::new(format!("{context}\u{4}{text}")) {
        // SAFETY: it returns either the pointer it is given, which is still alive, or a text that is never freed.
        let found = unsafe { CStr::from_ptr(dgettext(DOMAIN.as_ptr(), key.as_ptr())) };
        if found != key.as_c_str() {
            translated = found.to_string_lossy().into_owned();
        }
    }
    fill(&translated, arguments)
}

/// In one go: what replaces a mark may have another one inside.
fn fill(text: &str, arguments: &[&str]) -> String {
    let mut filled = String::with_capacity(text.len());
    let mut rest = text;
    while let Some(at) = rest.find('%') {
        filled.push_str(&rest[..at]);
        let digit = rest[at + 1..]
            .chars()
            .next()
            .and_then(|digit| digit.to_digit(10));
        match digit.and_then(|digit| arguments.get((digit as usize).checked_sub(1)?)) {
            Some(argument) => {
                filled.push_str(argument);
                rest = &rest[at + 2..];
            }
            None => {
                filled.push('%');
                rest = &rest[at + 1..];
            }
        }
    }
    filled + rest
}

#[cfg(test)]
mod tests {
    use super::fill;

    #[test]
    fn arguments_are_not_replaced_twice() {
        assert_eq!(fill("%1 (%2)", &["100%2", "b"]), "100%2 (b)");
        assert_eq!(fill("50% %3 ñ", &["a"]), "50% %3 ñ");
    }
}
