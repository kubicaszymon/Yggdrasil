Acts as a control agent that runs constantly by systemd.
Receives command from remote operator (UI), validate settings and write config file that will be later read by [[perun32-lsl-daemon]].

Starts and stops [[perun32-lsl-daemon]].

Main stack: Lua.