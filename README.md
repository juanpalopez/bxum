# bxum

A web framework for [Blood](https://blood-lang.org/), and a rewrite of [axum](https://github.com/tokio-rs/axum) in it: routing, extractors, responses, middleware, WebSockets, server-sent events, and the HTTP/1.1 server underneath. It uses Blood's standard library and nothing else.

Needs Blood 0.0.25. Blood is an early pre-alpha and its cryptography is unaudited: keep bxum behind a reverse proxy, which also does TLS.

```blood
namespace hello

@derive(std.Json)
struct User { name: str }

fn app(mut r: bxum.Router) {
    r.get0("/", { => "Hello, World!" })
    r.get("/users/{id}", { (id: bxum.Path<u64>) -> str => "user ${id.value}" })
    r.post("/users", { (user: bxum.Json<User>) -> (bxum.StatusCode, str) => (bxum.StatusCode.Created, user.value.name.clone()) })
}

pub fn main() needs { bxum.Peers } fails { bxum.ServeError } {
    provide { std.sys.Host, std.tasks.PoolTasks } { bxum.serve(3000, { mut r => app(mut r) })? }
}
```

Run an example with `blood run hello_world.main`, `todos.main` (a JSON API) or `chat.main` (WebSockets and server-sent events). Run the tests with `blood test`.

## How an app works

An app is a function that names its routes. It runs once when the server starts, to learn them, and once for each request, when only the wanted handler runs. Code between the routes therefore runs every time: keep it to routes.

Handlers are plain blocking functions. They capture the app's state and use its services, so there is no `State` extractor. The digit in `get0`, `get`, `get2` up to `get4` is the number of extractors.

## From axum

| axum | bxum |
| --- | --- |
| `Router::new().route("/", get(h))` | `r.get("/", h)` |
| `.nest("/api", routes)` | `r.nest("/api") { mut r => .. }` |
| `.merge(other)` | call the other app function with the same `r` |
| `.with_state(s)`, `State<S>` | capture `s` in the handler |
| `.layer(from_fn(f))`, `.route_layer(..)` | `r.layer(f, routes)`, `r.route_layer(f, routes)` |
| `from_fn_with_state` | `r.layer_with(s, f, routes)` |
| `map_request`, `map_response`, `from_extractor` | `r.map_request`, `r.map_response`, `r.require<A>` |
| `.fallback`, `.method_not_allowed_fallback` | the same names |
| `DefaultBodyLimit` | `r.body_limit(bytes) { mut r => .. }` |
| `Path`, `Query`, `Form`, `Json`, `Multipart`, `Extension`, `ConnectInfo` | the same names; the value is in `.value` |
| `#[derive(Deserialize)]` for `Path`, `Query`, `Form` | `@derive(bxum.Params)` |
| `#[derive(FromRequest)]`, `#[debug_handler]`, `#[derive(TypedPath)]` | `@derive(bxum.FromRequest)`, `@derive(bxum.Handler)`, `@derive(bxum.TypedPath)` |
| `WebSocketUpgrade` | `r.websocket(path, options, body)` |
| `Sse` | `r.sse(path, body)` |
| `CookieJar`, `SignedCookieJar`, `PrivateCookieJar` | the same names |
| tower-http's `ServeDir`, `CorsLayer`, `TraceLayer`, `CompressionLayer` | `r.serve_dir`, `r.cors`, `r.trace_http`, `r.compression` |
| `axum::serve(..).with_graceful_shutdown(..)` | `bxum.serve`; `bxum.serve_until` with a `bxum.Stop` |

## The server

One task waits on all connections. A connection takes a worker only while its handler runs, so idle connections and slow clients cost a few kilobytes and no thread. The pool starts with one worker for each CPU and grows, up to 250, when handlers block. `bxum.ServeConfig` has the limits and timeouts.

A stream or WebSocket keeps a worker for as long as it is open. That is the price of blocking handlers: about 230 may be open at once on 16 CPUs, and more get a 503.

SIGINT and SIGTERM stop the server: running requests get 30 seconds to finish.

## What is different

- HTTP/1.1 only, no HTTP/2 or TLS.
- Request bodies are read before the handler runs, up to the route's limit (2 MiB unless set). A handler cannot read a body as a stream.
- No tower: middleware is a function, and there is no `Service` to plug in.
- `ConnectInfo` needs C's `getpeername`. An app that wants it provides `bxum.Peers.Libc` and `std.os.Libc`, and declares `ffi: Ffi {}` in its package file. The rate limiter needs it too, to tell peers apart.
- `SignedCookieJar` and `PrivateCookieJar` are made with `from_headers(headers, key)`, because an extractor cannot see the app's key.
- A trap in a handler (an index out of bounds, an overflow) ends the process, as Blood has no unwinding. Run the server under a supervisor.

## License

axum is under the MIT license; its notice is in [LICENSE-axum](LICENSE-axum).
