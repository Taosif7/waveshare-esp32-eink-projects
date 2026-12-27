"""Inject WIFI_SSID / WIFI_PASS from the workspace-root .env when present.

AP mode (the default) does not need credentials. STA fallback
(-DPOND_POP_WIFI_STA=1) fails the build if they are missing.
"""

Import("env")  # type: ignore[name-defined]  # noqa: F821 — PlatformIO SCons

from pathlib import Path

ROOT = Path(env["PROJECT_DIR"]).resolve().parent  # type: ignore[name-defined]
ENV_PATH = ROOT / ".env"


def load_dotenv(path: Path) -> dict[str, str]:
    values: dict[str, str] = {}
    if not path.is_file():
        return values
    for raw in path.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#") or "=" not in line:
            continue
        key, value = line.split("=", 1)
        values[key.strip()] = value.strip().strip('"').strip("'")
    return values


def wants_sta() -> bool:
    flags = env.get("BUILD_FLAGS", [])  # type: ignore[name-defined]
    blob = " ".join(str(f) for f in flags)
    cpp = env.get("CPPDEFINES", [])  # type: ignore[name-defined]
    blob += " " + " ".join(str(x) for x in cpp)
    return "POND_POP_WIFI_STA" in blob


vars = load_dotenv(ENV_PATH)
ssid = vars.get("WIFI_SSID", "")
password = vars.get("WIFI_PASS", "")
have_creds = bool(ssid) and ssid != "your-network" and bool(password) and password != "your-password"

if have_creds:
    env.Append(  # type: ignore[name-defined]
        CPPDEFINES=[
            ("WIFI_SSID", env.StringifyMacro(ssid)),  # type: ignore[name-defined]
            ("WIFI_PASS", env.StringifyMacro(password)),  # type: ignore[name-defined]
        ]
    )
    print(f"Wi-Fi credentials loaded from {ENV_PATH.name} (SSID={ssid!r})")
elif wants_sta():
    print()
    print("ERROR: STA fallback needs WIFI_SSID and WIFI_PASS in the workspace-root .env")
    print(f"       expected file: {ENV_PATH}")
    print("       copy .env.example → .env and fill in your home Wi-Fi.")
    print()
    env.Exit(1)  # type: ignore[name-defined]
else:
    print("No Wi-Fi credentials; AP mode does not need them.")
