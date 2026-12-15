"""Constants for the CX-5 climate remote integration."""
from datetime import timedelta

DOMAIN = "cx5_controller"

CONF_FINGERPRINT = "fingerprint"
CONF_KEY_ID = "key_id"
CONF_PRIVATE_KEY = "private_key"
CONF_IDLE_POLL_MINUTES = "idle_poll_minutes"

DEFAULT_PORT = 443

# Polling. The device is on metered cellular data, so idle polling is slow (an option, in minutes); it
# speeds up while the engine runs. Commands sent from Home Assistant are followed by job polling, so a slow
# idle poll only delays noticing changes made elsewhere (a key-fob start, a reboot).
DEFAULT_IDLE_POLL_MINUTES = 5
MIN_IDLE_POLL_MINUTES = 1
MAX_IDLE_POLL_MINUTES = 60
POLL_ENGINE = timedelta(seconds=15)

# The device allows 30 challenges per minute per address and every call (state, job poll) uses one.
JOB_POLL_SECONDS = 3.0
JOB_TIMEOUT_SECONDS = 120.0

# Controls with a slow "homing" run wait for the user to stop tapping before sending one absolute command.
DEBOUNCE_SLOW = 1.5
DEBOUNCE_NONE = 0.0

HEATER_OPTIONS = ["off", "low", "medium", "high"]

EVENT_REMOTE_START = f"{DOMAIN}_remote_start"
EVENT_COMMAND_FAILED = f"{DOMAIN}_command_failed"

RS_STARTING = "starting"
