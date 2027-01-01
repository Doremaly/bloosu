// What bc_fetched answers besides the share that has come, 0 to 1. The slot is free again after any of these.
enum { FETCH_READY = 2, FETCH_FAILED = -1, FETCH_LIMITED = -2, FETCH_REFUSED = -3, FETCH_MISSING = -4 };
enum { FETCHES = 64, MIRROR_LINES = 4 };
// The mirror wants to know who asks, and bans who goes on after "too many requests". It alone gets this name.
static const char *const MIRROR = "catboy.best";
static const char *const FETCH_NAME = "Bloosu/0.9.0 (+https://github.com/Doremaly/bloosu)";
