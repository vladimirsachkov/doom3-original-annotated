# The `neo/curl` module — the libcurl library (third-party code)

## What this is in plain words

`curl` is a ready-made third-party library for working with the network over HTTP, HTTPS, FTP, etc. id Software put it into the source tree so that the engine could download/send data over the network.

## Structure

| Folder | What's inside |
|---|---|
| `include/` | Headers of the public libcurl API (`curl/curl.h` and others). |
| `lib/` | The sources of the library itself (various protocols, connections, TLS, etc.). |
| `src/` | The sources of the `curl` utility (an example of using the library). |
| `docs/`, `tests/`, `packages/` | Documentation, tests and packaging files of the original libcurl. |

## Important

- This is **not Doom 3 code**. When Curl is updated, edits in comments here are easily lost; such libraries are usually not commented by hand (they have their own documentation).
- The libcurl license differs from id Software's GPL — see the files inside `neo/curl`.
- Whether to comment this module should be agreed separately; by default it comes in the last batch.

## Comment status

Not commented yet.
