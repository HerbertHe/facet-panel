"""Create unique, local-only provisioning credentials. Never overwrite a file."""
import base64
import secrets
from pathlib import Path

root = Path(__file__).resolve().parents[1]
ssid = 'FACET-Setup-' + secrets.token_hex(3).upper()
password = secrets.token_hex(8)
key = base64.b64encode(secrets.token_bytes(32)).decode()
with open(root/'secrets.yaml', 'x', encoding='utf-8', opener=lambda *a, **kw: __import__('os').open(a[0], a[1], 0o600)) as f:
    f.write(f'api_key: "{key}"\nota_password: "{secrets.token_hex(24)}"\nsetup_ssid: "{ssid}"\nsetup_password: "{password}"\nsetup_wifi_qr: "WIFI:T:WPA;S:{ssid};P:{password};;"\n')
print('Created secrets.yaml; keep this file private.')
