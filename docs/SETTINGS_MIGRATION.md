# Migration of settings — 3.0.11 pre-publication builds

Third Review Consolidated Candidate removes the old tv3 prefixes. The six profiles, 27 values/defaults, validation and UI labels are preserved. No registry or automatic Windhawk write. Existing local installations may otherwise reset or lose custom preferences.

Before replacing the source, copy the **mod's own** settings JSON from its Advanced tab (if exposed by your Windhawk build) to a UTF-8 file outside the project, e.g. `backup.json`. Also keep the old installed source. If there is no JSON view, record the selected profile and custom values, then reapply them through Settings after installation. Do not use a global settings file or share personal paths/credentials.

From the Developer package root, run:

```
python tools/migrate_settings.py --input "C:\path with spaces\backup.json" --out "C:\path with spaces\migrated.json"
```

Review the new JSON, install the new source, then apply the migrated JSON through Windhawk's mod settings interface, if available. Otherwise restore via the normal settings controls. Confirm the profile and custom values. The tool supports flattened or nested objects, preserves values and unrelated keys, rejects duplicate/conflicting keys, and does not overwrite the backup or existing output. It does not authenticate the JSON format as an export from Windhawk. Manual UI is the fallback.

| Old | New |
|---|---|
| tv3Profile | profile |
| tv3CustomLimits | customLimits |
| tv3General.* | general.* |
| tv3Text.* | text.* |
| tv3Editor.* | editor.* |

Restore the original source + untouched original settings if rollback is necessary. The 27-key mapping has been verified against the previous full package; actual UI import and persistence are part of the final Windows round.
