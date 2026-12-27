use crate::error::{CommandError, ErrorKind, Result};
use crate::platform::Keychain;
use serde::{Deserialize, Serialize};
use serde_json::json;
use std::time::{Duration, SystemTime, UNIX_EPOCH};
use url::Url;

const TIMEOUT: Duration = Duration::from_secs(8);
// The server issues 24 hour sessions. The expiry is metadata; the token stays in the keychain.
const SESSION_LIFETIME_SECS: u64 = 24 * 60 * 60;

#[derive(Clone, Debug, Serialize, Deserialize)]
pub struct SessionInfo {
    pub token: String,
    pub steam_id: u64,
    pub persona_name: String,
    pub server: String,
    pub expires_at: u64,
}

#[derive(Deserialize)]
struct LoginPayload {
    session_token: String,
    steam_id: u64,
    persona_name: String,
}

fn input_has_explicit_port(input: &str) -> bool {
    let authority = input
        .split_once("://")
        .map(|(_, rest)| rest)
        .unwrap_or(input)
        .split('/')
        .next()
        .unwrap_or_default();

    if authority.starts_with('[') {
        return authority
            .split_once(']')
            .is_some_and(|(_, suffix)| suffix.starts_with(':') && suffix.len() > 1);
    }

    authority
        .rsplit_once(':')
        .is_some_and(|(host, port)| !host.contains(':') && !port.is_empty())
}

/// Parses supported server forms. Explicit schemes are respected; a bare host
/// tries HTTPS first and falls back to HTTP only when the HTTPS connection cannot be made.
pub fn server_candidates(server: &str) -> Result<Vec<String>> {
    let raw = server.trim();
    if raw.is_empty() {
        return Err(CommandError::new(
            ErrorKind::InvalidServer,
            "Enter a server host or URL.",
        ));
    }
    if raw.contains('\'') {
        return Err(CommandError::new(
            ErrorKind::InvalidServer,
            "Invalid server hostname. Hostnames cannot contain apostrophes.",
        ));
    }
    let explicit_scheme = raw.starts_with("http://") || raw.starts_with("https://");
    if !explicit_scheme && raw.contains("://") {
        return Err(CommandError::new(
            ErrorKind::InvalidServer,
            "Only http:// and https:// server URLs are supported.",
        ));
    }

    // A single-label bare hostname is often entered as an mDNS short name. Try its
    // literal host first, then the standard .local name for both transport schemes.
    let short_name_probe = Url::parse(&format!("https://{raw}")).ok();
    let try_mdns_suffix = !explicit_scheme
        && short_name_probe
            .as_ref()
            .and_then(|url| url.host_str())
            .is_some_and(|host| {
                !host.contains('.')
                    && !host.contains(':')
                    && !host.eq_ignore_ascii_case("localhost")
            });

    let primary_inputs = if explicit_scheme {
        vec![raw.to_owned()]
    } else {
        vec![format!("https://{raw}"), format!("http://{raw}")]
    };
    let mut inputs = Vec::with_capacity(if try_mdns_suffix {
        4
    } else {
        primary_inputs.len()
    });
    for input in primary_inputs {
        inputs.push(input.clone());
        if try_mdns_suffix {
            if let Ok(mut local_url) = Url::parse(&input) {
                if let Some(host) = local_url.host_str() {
                    let local_host = format!("{host}.local");
                    if local_url.set_host(Some(&local_host)).is_ok() {
                        inputs.push(local_url.to_string());
                    }
                }
            }
        }
    }

    let mut candidates = Vec::with_capacity(inputs.len());
    for input in inputs {
        // The URL crate canonicalizes :80 and :443 away. Preserve their meaning by
        // distinguishing an explicitly supplied default port from a portless URL.
        let explicit_port = input_has_explicit_port(&input);
        let mut url = Url::parse(&input).map_err(|_| {
            CommandError::new(
                ErrorKind::InvalidServer,
                "Invalid server address. Use a valid IP, DNS name, or mDNS name such as server-node.local. Hostnames cannot contain apostrophes.",
            )
        })?;
        if !matches!(url.scheme(), "http" | "https")
            || url.host_str().is_none()
            || !url.username().is_empty()
            || url.password().is_some()
            || url.port() == Some(0)
            || (url.path() != "/" && !url.path().is_empty())
            || url.query().is_some()
            || url.fragment().is_some()
        {
            return Err(CommandError::new(
                ErrorKind::InvalidServer,
                "Enter only a server host and optional port. Paths, credentials, query strings, and fragments are not supported.",
            ));
        }
        if url.port().is_none() && !explicit_port {
            url.set_port(Some(8081)).map_err(|_| {
                CommandError::new(
                    ErrorKind::InvalidServer,
                    "The server address has an invalid port.",
                )
            })?;
        }
        let base = url.as_str().trim_end_matches('/').to_owned();
        if !candidates.contains(&base) {
            candidates.push(base);
        }
    }
    Ok(candidates)
}

/// Returns the preferred canonical URL. A bare host prefers HTTPS; network requests
/// use server_candidates to perform the HTTP fallback if transport negotiation fails.
pub fn validate_server(server: &str) -> Result<String> {
    server_candidates(server)?
        .into_iter()
        .next()
        .ok_or_else(|| CommandError::new(ErrorKind::InvalidServer, "Enter a server address."))
}

pub(crate) fn is_certificate_validation_error(error: &ureq::Error) -> bool {
    let ureq::Error::Transport(transport) = error else {
        return false;
    };
    let mut source = std::error::Error::source(transport);
    while let Some(cause) = source {
        let details = format!("{cause:?}").to_ascii_lowercase();
        if details.contains("invalidcertificate") || details.contains("invalidcertrevocationlist") {
            return true;
        }
        source = std::error::Error::source(cause);
    }
    false
}

fn request_with_fallback<F>(server: &str, mut send: F) -> Result<(String, ureq::Response)>
where
    F: FnMut(&str) -> std::result::Result<ureq::Response, Box<ureq::Error>>,
{
    let candidates = server_candidates(server)?;
    for (index, base_url) in candidates.iter().enumerate() {
        match send(base_url) {
            Ok(response) => return Ok((base_url.clone(), response)),
            Err(error)
                if matches!(error.as_ref(), ureq::Error::Transport(_))
                    && index + 1 < candidates.len()
                    && !is_certificate_validation_error(error.as_ref()) =>
            {
                continue;
            }
            Err(error) if is_certificate_validation_error(error.as_ref()) => {
                return Err(CommandError::new(
                    ErrorKind::ServerError,
                    "The HTTPS certificate could not be verified. Use a trusted certificate, or explicitly enter http:// only on a trusted network.",
                ));
            }
            Err(error) => return Err(map_http_error(*error)),
        }
    }
    Err(CommandError::new(
        ErrorKind::Unreachable,
        "Could not reach the SAPIE server using HTTPS or HTTP.",
    ))
}

fn validate_api_path(path: &str) -> Result<()> {
    if !path.starts_with('/')
        || path.len() < 2
        || path.contains("//")
        || path.contains("..")
        || path.contains('\\')
        || path.contains('?')
        || path.contains('#')
        || path.chars().any(char::is_whitespace)
    {
        return Err(CommandError::new(
            ErrorKind::InvalidArgument,
            "The server path is not valid.",
        ));
    }
    Ok(())
}

fn map_http_error(error: ureq::Error) -> CommandError {
    match error {
        ureq::Error::Status(400, _) => CommandError::new(
            ErrorKind::InvalidArgument,
            "The server rejected the request.",
        ),
        ureq::Error::Status(401, _) => CommandError::new(
            ErrorKind::TokenExpired,
            "The session has ended. Sign in again.",
        ),
        ureq::Error::Status(403, _) => CommandError::new(
            ErrorKind::PermissionDenied,
            "The server refused this account.",
        ),
        ureq::Error::Status(404, _) => CommandError::new(
            ErrorKind::NotFound,
            "The server could not find that account or request.",
        ),
        ureq::Error::Status(405, _) => CommandError::new(
            ErrorKind::ServerTooOld,
            "The server does not provide this route. Update the SAPIE server.",
        ),
        ureq::Error::Status(409, _) => CommandError::new(
            ErrorKind::InvalidArgument,
            "The server says that request already exists.",
        ),
        ureq::Error::Status(410, _) => {
            CommandError::new(ErrorKind::NotFound, "That invite link has expired.")
        }
        ureq::Error::Status(429, _) => CommandError::new(
            ErrorKind::ServerError,
            "The server is limiting requests. Try again later.",
        ),
        ureq::Error::Status(code, _) => CommandError::new(
            ErrorKind::ServerError,
            format!("The server returned HTTP {code}."),
        ),
        ureq::Error::Transport(error) => CommandError::new(
            ErrorKind::Unreachable,
            format!("Could not reach the SAPIE server: {error}"),
        ),
    }
}

// JSON numbers are doubles on the Qt side, which would lose precision on
// 64-bit Steam IDs. Send identifiers as strings across the ABI instead.
fn stringify_ids(value: &mut serde_json::Value) {
    match value {
        serde_json::Value::Object(map) => {
            for (key, child) in map.iter_mut() {
                if matches!(
                    key.as_str(),
                    "steam_id" | "from_steam_id" | "to_steam_id" | "lobby_id" | "owner" | "id"
                ) && child.is_number()
                {
                    let text = child.to_string();
                    *child = serde_json::Value::String(text);
                } else {
                    stringify_ids(child);
                }
            }
        }
        serde_json::Value::Array(items) => {
            for item in items {
                stringify_ids(item);
            }
        }
        _ => {}
    }
}

/// Sends a request to the authenticated user API. The token is read from the
/// keychain here and never crosses the C ABI. Callers supply only fixed paths.
pub fn server_request(
    server: &str,
    method: &str,
    path: &str,
    body: Option<&str>,
    store: &dyn Keychain,
) -> Result<String> {
    validate_api_path(path)?;
    let method = method.trim().to_ascii_uppercase();
    if !matches!(method.as_str(), "GET" | "POST" | "DELETE") {
        return Err(CommandError::new(
            ErrorKind::InvalidArgument,
            "The HTTP method is not supported.",
        ));
    }
    let token = store
        .get()?
        .filter(|token| !token.is_empty())
        .ok_or_else(|| {
            CommandError::new(
                ErrorKind::TokenExpired,
                "The session has ended. Sign in again.",
            )
        })?;
    let auth = format!("Bearer {token}");
    let (_, response) = request_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1{path}");
        let request = ureq::request(&method, &url)
            .timeout(TIMEOUT)
            .set("Authorization", &auth);
        match body {
            Some(body) => request
                .set("Content-Type", "application/json")
                .send_string(body)
                .map_err(Box::new),
            None => request.call().map_err(Box::new),
        }
    })?;
    let body = response.into_string().map_err(|e| {
        CommandError::new(
            ErrorKind::ServerError,
            format!("The server returned an unreadable response: {e}"),
        )
    })?;
    if body.trim().is_empty() {
        return Ok("{}".to_string());
    }
    let mut value: serde_json::Value = serde_json::from_str(&body).map_err(|e| {
        CommandError::new(
            ErrorKind::ServerError,
            format!("The server returned invalid JSON: {e}"),
        )
    })?;
    stringify_ids(&mut value);
    serde_json::to_string(&value).map_err(|e| {
        CommandError::new(
            ErrorKind::ServerError,
            format!("The server response could not be encoded: {e}"),
        )
    })
}

/// Clears the local token before attempting server-side revocation.
/// A network failure must never leave this device signed in.
pub fn revoke_token(server: Option<&str>, store: &dyn Keychain) -> Result<()> {
    let token = store.get()?;
    store.clear()?;
    if let (Some(server), Some(token)) = (server, token.filter(|token| !token.is_empty())) {
        let auth = format!("Bearer {token}");
        request_with_fallback(server, |base_url| {
            let url = format!("{base_url}/api/v1/logout");
            ureq::post(&url)
                .timeout(Duration::from_secs(2))
                .set("Authorization", &auth)
                .call()
                .map_err(Box::new)
        })?;
    }
    Ok(())
}

pub fn now_secs() -> u64 {
    SystemTime::now()
        .duration_since(UNIX_EPOCH)
        .unwrap_or_default()
        .as_secs()
}

pub fn is_expired(expires_at: Option<u64>) -> bool {
    match expires_at {
        Some(value) if value > now_secs() => false,
        Some(_) | None => true,
    }
}

pub fn test_connection(server: &str) -> Result<()> {
    request_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1/config");
        ureq::get(&url).timeout(TIMEOUT).call().map_err(Box::new)
    })
    .map(|_| ())
    .map_err(|error| {
        if error.kind == ErrorKind::NotFound || error.kind == ErrorKind::ServerTooOld {
            CommandError::new(
                ErrorKind::ServerTooOld,
                "The server does not provide the SAPIE user API. Update the SAPIE server.",
            )
        } else {
            error
        }
    })
}

/// Creates an account through the server's public registration endpoint.
pub fn register(server: &str, username: &str, password: &str) -> Result<()> {
    if username.trim().is_empty() || password.is_empty() {
        return Err(CommandError::new(
            ErrorKind::InvalidArgument,
            "Username and password are required to create an account.",
        ));
    }

    request_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1/register");
        ureq::post(&url)
            .timeout(TIMEOUT)
            .set("Content-Type", "application/json")
            .send_json(json!({ "username": username.trim(), "password": password }))
            .map_err(Box::new)
    })
    .map(|_| ())
    .map_err(|error| match error.kind {
        ErrorKind::PermissionDenied => CommandError::new(
            ErrorKind::PermissionDenied,
            "Registration is disabled on this server. Ask the server owner to enable it with --allow-register.",
        ),
        ErrorKind::InvalidArgument => CommandError::new(
            ErrorKind::InvalidArgument,
            "That username is already registered, or the server rejected the account details.",
        ),
        ErrorKind::NotFound | ErrorKind::ServerTooOld => CommandError::new(
            ErrorKind::ServerTooOld,
            "The server does not provide the public registration API. Update the SAPIE server.",
        ),
        _ => error,
    })
}

pub fn login(
    server: &str,
    username: &str,
    password: &str,
    store: &dyn Keychain,
) -> Result<SessionInfo> {
    if username.trim().is_empty() || password.is_empty() {
        return Err(CommandError::new(
            ErrorKind::BadCredentials,
            "Username and password are required.",
        ));
    }
    let (server, response) = request_with_fallback(server, |base_url| {
        let url = format!("{base_url}/api/v1/login");
        ureq::post(&url)
            .timeout(TIMEOUT)
            .set("Content-Type", "application/json")
            .send_json(json!({ "username": username.trim(), "password": password }))
            .map_err(Box::new)
    })
    .map_err(|error| match error.kind {
        ErrorKind::TokenExpired | ErrorKind::PermissionDenied => {
            CommandError::new(ErrorKind::BadCredentials, "Wrong username or password.")
        }
        ErrorKind::NotFound | ErrorKind::ServerTooOld => CommandError::new(
            ErrorKind::ServerTooOld,
            "The server does not provide the SAPIE login API. Update the SAPIE server.",
        ),
        _ => error,
    })?;
    let payload: LoginPayload = response.into_json().map_err(|e| {
        CommandError::new(
            ErrorKind::ServerError,
            format!("The server returned an unreadable login response: {e}"),
        )
    })?;
    if payload.session_token.is_empty() || payload.steam_id == 0 {
        return Err(CommandError::new(
            ErrorKind::ServerError,
            "The server returned an incomplete login response.",
        ));
    }
    store.set(&payload.session_token)?;
    Ok(SessionInfo {
        token: payload.session_token,
        steam_id: payload.steam_id,
        persona_name: payload.persona_name,
        server,
        expires_at: now_secs() + SESSION_LIFETIME_SECS,
    })
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::platform::{FakePlatform, Platform};
    use std::io::{Read, Write};
    use std::net::{TcpListener, TcpStream};
    use std::sync::mpsc;
    use std::thread;

    fn serve_once(status: &str, body: &str) -> (String, thread::JoinHandle<()>) {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = listener.local_addr().unwrap();
        let response = format!(
            "HTTP/1.1 {status}\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{body}",
            body.len()
        );
        let handle = thread::spawn(move || {
            let (mut stream, _) = listener.accept().unwrap();
            let mut request = [0u8; 4096];
            let _ = stream.read(&mut request);
            stream.write_all(response.as_bytes()).unwrap();
        });
        (format!("http://127.0.0.1:{}", addr.port()), handle)
    }

    #[test]
    fn bare_host_falls_back_to_http_when_tls_is_not_available() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = listener.local_addr().unwrap();
        let handle = thread::spawn(move || {
            // First connection is the HTTPS probe. Closing it simulates an HTTP-only service.
            let (mut tls_probe, _) = listener.accept().unwrap();
            let mut probe = [0u8; 1024];
            let _ = tls_probe.read(&mut probe);
            drop(tls_probe);

            // The client then retries the same port using HTTP.
            let (mut request, _) = listener.accept().unwrap();
            let mut buffer = [0u8; 4096];
            let _ = request.read(&mut buffer);
            let body = r#"{"allow_register":false}"#;
            let response = format!(
                "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{}",
                body.len(),
                body
            );
            request.write_all(response.as_bytes()).unwrap();
        });

        let server = format!("127.0.0.1:{}", addr.port());
        let (selected, response) = request_with_fallback(&server, |base_url| {
            ureq::get(&format!("{base_url}/api/v1/config"))
                .call()
                .map_err(Box::new)
        })
        .unwrap();
        assert!(selected.starts_with("http://"));
        assert!(response.into_string().unwrap().contains("allow_register"));
        handle.join().unwrap();
    }

    #[test]
    fn server_addresses_are_validated() {
        assert_eq!(
            validate_server(" 127.0.0.1:8081 ").unwrap(),
            "https://127.0.0.1:8081"
        );
        assert_eq!(
            validate_server("http://127.0.0.1:8081").unwrap(),
            "http://127.0.0.1:8081"
        );
        assert_eq!(
            validate_server("https://127.0.0.1:8081").unwrap(),
            "https://127.0.0.1:8081"
        );
        assert_eq!(
            validate_server("http://127.0.0.1").unwrap(),
            "http://127.0.0.1:8081"
        );
        assert_eq!(
            validate_server("https://127.0.0.1").unwrap(),
            "https://127.0.0.1:8081"
        );
        assert_eq!(
            server_candidates("https://127.0.0.1:443").unwrap(),
            vec!["https://127.0.0.1"]
        );
        assert_eq!(
            server_candidates("http://127.0.0.1:80").unwrap(),
            vec!["http://127.0.0.1"]
        );
        assert_eq!(
            server_candidates("https://[::1]:443").unwrap(),
            vec!["https://[::1]"]
        );
        assert_eq!(
            server_candidates("127.0.0.1").unwrap(),
            vec!["https://127.0.0.1:8081", "http://127.0.0.1:8081"]
        );
        assert_eq!(
            server_candidates("server-node").unwrap(),
            vec![
                "https://server-node:8081",
                "https://server-node.local:8081",
                "http://server-node:8081",
                "http://server-node.local:8081"
            ]
        );
        assert_eq!(
            server_candidates("server-node.local").unwrap(),
            vec![
                "https://server-node.local:8081",
                "http://server-node.local:8081"
            ]
        );
        assert_eq!(
            server_candidates("server-node:8081").unwrap(),
            vec![
                "https://server-node:8081",
                "https://server-node.local:8081",
                "http://server-node:8081",
                "http://server-node.local:8081"
            ]
        );
        assert_eq!(
            server_candidates("oh-hay-its-my-server.local:8081").unwrap(),
            vec![
                "https://oh-hay-its-my-server.local:8081",
                "http://oh-hay-its-my-server.local:8081"
            ]
        );
        assert_eq!(
            server_candidates("http://[::1]").unwrap(),
            vec!["http://[::1]:8081"]
        );
        assert_eq!(
            server_candidates("https://host:0").unwrap_err().kind,
            ErrorKind::InvalidServer
        );
        assert_eq!(
            server_candidates("https://host/path").unwrap_err().kind,
            ErrorKind::InvalidServer
        );
        assert_eq!(
            server_candidates("https://oh-hay-it's-my-server.local:8081")
                .unwrap_err()
                .kind,
            ErrorKind::InvalidServer
        );
    }

    #[test]
    fn login_stores_token_in_the_injected_store_only() {
        let (server, handle) = serve_once(
            "200 OK",
            r#"{"session_token":"tok-123","steam_id":76561197960265731,"persona_name":"Alice"}"#,
        );
        let store = FakePlatform::default();
        let session = login(&server, "alice", "pw", &store).unwrap();
        handle.join().unwrap();
        assert_eq!(session.token, "tok-123");
        assert_eq!(session.steam_id, 76561197960265731);
        assert_eq!(session.persona_name, "Alice");
        assert_eq!(store.keychain().get().unwrap().as_deref(), Some("tok-123"));
        assert!(session.expires_at > now_secs());
    }

    #[test]
    fn login_reports_specific_auth_and_age_errors() {
        let (server, handle) = serve_once("401 Unauthorized", "unauthorized");
        let error = login(&server, "alice", "bad", &FakePlatform::default()).unwrap_err();
        handle.join().unwrap();
        assert_eq!(error.kind, ErrorKind::BadCredentials);
        assert!(!error.message.contains("bad"));

        let (server, handle) = serve_once("404 Not Found", "not found");
        let error = login(&server, "alice", "pw", &FakePlatform::default()).unwrap_err();
        handle.join().unwrap();
        assert_eq!(error.kind, ErrorKind::ServerTooOld);
    }

    #[test]
    fn registration_posts_credentials_to_the_public_endpoint() {
        let (server, requests, handle) =
            serve_with_capture("201 Created", r#"{"steam_id":76561197960265731}"#);
        register(&server, "alice", "pw").unwrap();
        handle.join().unwrap();

        let request = requests.recv().unwrap();
        let (headers, body) = request.split_once("\r\n\r\n").unwrap();
        assert!(headers.starts_with("POST /api/v1/register HTTP/1.1"));
        let payload: serde_json::Value = serde_json::from_str(body).unwrap();
        assert_eq!(payload["username"], "alice");
        assert_eq!(payload["password"], "pw");
    }

    #[test]
    fn registration_reports_when_the_server_disables_it() {
        let (server, _requests, handle) =
            serve_with_capture("403 Forbidden", "registration is disabled");
        let error = register(&server, "alice", "pw").unwrap_err();
        handle.join().unwrap();

        assert_eq!(error.kind, ErrorKind::PermissionDenied);
        assert!(error.message.contains("--allow-register"));
    }

    #[test]
    fn unreachable_server_is_specific() {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let server = format!("http://127.0.0.1:{}", listener.local_addr().unwrap().port());
        let handle = thread::spawn(move || {
            let (_stream, _) = listener.accept().unwrap();
        });
        let error = login(&server, "alice", "pw", &FakePlatform::default()).unwrap_err();
        handle.join().unwrap();
        assert_eq!(error.kind, ErrorKind::Unreachable);
    }

    #[test]
    fn expiry_needs_a_live_timestamp() {
        assert!(is_expired(None));
        assert!(is_expired(Some(now_secs() - 1)));
        assert!(!is_expired(Some(now_secs() + 3600)));
    }

    fn read_http_request(stream: &mut TcpStream) -> String {
        let mut request = Vec::new();
        let mut buffer = [0u8; 4096];
        let mut expected_len = None;

        loop {
            let size = stream.read(&mut buffer).unwrap();
            assert!(
                size > 0,
                "connection closed before the request was complete"
            );
            request.extend_from_slice(&buffer[..size]);

            if expected_len.is_none() {
                if let Some(header_end) =
                    request.windows(4).position(|window| window == b"\r\n\r\n")
                {
                    let headers = String::from_utf8_lossy(&request[..header_end]);
                    let content_length = headers
                        .lines()
                        .find_map(|line| {
                            let (name, value) = line.split_once(':')?;
                            name.eq_ignore_ascii_case("content-length")
                                .then(|| value.trim().parse::<usize>().ok())
                                .flatten()
                        })
                        .unwrap_or(0);
                    expected_len = Some(header_end + 4 + content_length);
                }
            }

            if expected_len.is_some_and(|length| request.len() >= length) {
                break;
            }
        }

        String::from_utf8_lossy(&request).into_owned()
    }

    fn serve_with_capture(
        status: &str,
        body: &str,
    ) -> (String, mpsc::Receiver<String>, thread::JoinHandle<()>) {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = listener.local_addr().unwrap();
        let response = format!(
            "HTTP/1.1 {status}\r\nContent-Type: application/json\r\nContent-Length: {}\r\nConnection: close\r\n\r\n{body}",
            body.len()
        );
        let (sender, receiver) = mpsc::channel();
        let handle = thread::spawn(move || {
            let (mut stream, _) = listener.accept().unwrap();
            sender.send(read_http_request(&mut stream)).unwrap();
            stream.write_all(response.as_bytes()).unwrap();
        });
        (
            format!("http://127.0.0.1:{}", addr.port()),
            receiver,
            handle,
        )
    }

    fn serve_empty_with_capture() -> (String, mpsc::Receiver<String>, thread::JoinHandle<()>) {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let addr = listener.local_addr().unwrap();
        let (sender, receiver) = mpsc::channel();
        let handle = thread::spawn(move || {
            let (mut stream, _) = listener.accept().unwrap();
            let mut request = [0u8; 8192];
            let size = stream.read(&mut request).unwrap();
            sender
                .send(String::from_utf8_lossy(&request[..size]).into_owned())
                .unwrap();
            stream
                .write_all(
                    b"HTTP/1.1 204 No Content\r\nContent-Length: 0\r\nConnection: close\r\n\r\n",
                )
                .unwrap();
        });
        (
            format!("http://127.0.0.1:{}", addr.port()),
            receiver,
            handle,
        )
    }

    #[test]
    fn authenticated_request_uses_the_keychain_and_a_fixed_path() {
        let (server, requests, handle) =
            serve_with_capture("200 OK", r#"{"friends":[],"incoming":[]}"#);
        let store = FakePlatform::default();
        store.keychain().set("tok-123").unwrap();
        let body = server_request(&server, "GET", "/friends", None, &store).unwrap();
        handle.join().unwrap();
        let request = requests.recv().unwrap();
        assert_eq!(body, r#"{"friends":[],"incoming":[]}"#);
        assert!(request.starts_with("GET /api/v1/friends HTTP/1.1"));
        assert!(request.contains("Authorization: Bearer tok-123"));
        assert!(!request.to_ascii_lowercase().contains("password"));
    }

    #[test]
    fn identifiers_cross_the_abi_as_strings() {
        let (server, _requests, handle) =
            serve_with_capture("200 OK", r#"{"friends":[{"steam_id":76561197960265731}]}"#);
        let store = FakePlatform::default();
        store.keychain().set("tok-123").unwrap();
        let body = server_request(&server, "GET", "/friends", None, &store).unwrap();
        handle.join().unwrap();
        assert!(body.contains(r#""steam_id":"76561197960265731""#));
    }

    #[test]
    fn authenticated_request_rejects_missing_token_and_unsafe_paths() {
        let store = FakePlatform::default();
        let error = server_request("127.0.0.1:8081", "GET", "/friends", None, &store).unwrap_err();
        assert_eq!(error.kind, ErrorKind::TokenExpired);
        store.keychain().set("tok-123").unwrap();
        for path in [
            "../logout",
            "/friends?all=1",
            "/friends/../logout",
            "friends",
        ] {
            let error = server_request("127.0.0.1:8081", "GET", path, None, &store).unwrap_err();
            assert_eq!(error.kind, ErrorKind::InvalidArgument);
        }
    }

    #[test]
    fn revoke_clears_the_token_after_logout() {
        let (server, requests, handle) = serve_empty_with_capture();
        let store = FakePlatform::default();
        store.keychain().set("tok-123").unwrap();
        revoke_token(Some(&server), &store).unwrap();
        handle.join().unwrap();
        let request = requests.recv().unwrap();
        assert!(request.starts_with("POST /api/v1/logout HTTP/1.1"));
        assert!(request.contains("Authorization: Bearer tok-123"));
        assert_eq!(store.keychain().get().unwrap(), None);
    }

    #[test]
    fn revoke_clears_the_local_token_when_the_server_is_offline() {
        let store = FakePlatform::default();
        store.keychain().set("tok-offline").unwrap();

        let result = revoke_token(Some("http://127.0.0.1:1"), &store);

        assert!(result.is_err());
        assert_eq!(store.keychain().get().unwrap(), None);
    }

    #[test]
    fn revoke_without_a_server_still_clears_the_local_token() {
        let store = FakePlatform::default();
        store.keychain().set("tok-local").unwrap();

        revoke_token(None, &store).unwrap();

        assert_eq!(store.keychain().get().unwrap(), None);
    }
}
