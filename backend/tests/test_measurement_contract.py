"""Run: backend/.venv/bin/python -m unittest discover -s backend/tests -v"""
import asyncio
import contextlib
import io
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'backend'))
import main


async def post_measurement(payload, token):
    body = json.dumps(payload).encode()
    messages = []
    headers = [(b'content-type', b'application/json')]
    if token is not None:
        headers.append((b'authorization', ('Bearer ' + token).encode()))
    scope = {
        'type': 'http', 'asgi': {'version': '3.0'}, 'http_version': '1.1',
        'method': 'POST', 'scheme': 'http', 'path': '/api/measurements',
        'raw_path': b'/api/measurements', 'query_string': b'', 'root_path': '',
        'headers': headers, 'server': ('testserver', 80), 'client': ('127.0.0.1', 1),
    }

    async def receive():
        return {'type': 'http.request', 'body': body, 'more_body': False}

    async def send(message):
        messages.append(message)

    with contextlib.redirect_stdout(io.StringIO()):
        await main.app(scope, receive, send)
    status = next(m['status'] for m in messages if m['type'] == 'http.response.start')
    data = b''.join(m.get('body', b'') for m in messages if m['type'] == 'http.response.body')
    return status, json.loads(data)


class MeasurementContractTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        # Exercise the actual C decoder and serializer, not a hand-written JSON fixture.
        with tempfile.TemporaryDirectory() as temp:
            binary = str(Path(temp) / 'measurement-test')
            subprocess.run([
                'cc', '-std=c11', '-Wall', '-Wextra', '-Werror',
                '-I', str(ROOT / 'firmware/main'),
                str(ROOT / 'firmware/main/measurement.c'),
                str(ROOT / 'firmware/tests/test_measurement.c'), '-o', binary,
            ], check=True)
            cls.payload = json.loads(subprocess.check_output([binary]))

    def setUp(self):
        self.old_token = main.API_TOKEN
        main.API_TOKEN = 'local-contract-test-token'

    def tearDown(self):
        main.API_TOKEN = self.old_token

    def test_firmware_payload_accepted(self):
        status, body = asyncio.run(post_measurement(self.payload, main.API_TOKEN))
        self.assertEqual(status, 200)
        self.assertTrue(body['success'])
        self.assertEqual(body['data'], self.payload)

    def test_wrong_token_rejected(self):
        status, _ = asyncio.run(post_measurement(self.payload, 'wrong-token'))
        self.assertEqual(status, 401)

    def test_missing_token_rejected(self):
        status, _ = asyncio.run(post_measurement(self.payload, None))
        self.assertIn(status, (401, 403))

    def test_missing_sensor_field_rejected(self):
        payload = dict(self.payload)
        del payload['temperature']
        status, _ = asyncio.run(post_measurement(payload, main.API_TOKEN))
        self.assertEqual(status, 422)

    def test_server_token_not_configured(self):
        main.API_TOKEN = None
        status, _ = asyncio.run(post_measurement(self.payload, 'test-token'))
        self.assertEqual(status, 500)
