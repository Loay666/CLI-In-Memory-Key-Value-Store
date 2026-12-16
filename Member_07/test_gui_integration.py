"""Member 7 tests; run with unittest discovery from repository root."""
import json
import sys
import tempfile
import textwrap
import unittest
from pathlib import Path

GUI_DIR = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(GUI_DIR))
from controller import KVController, CCommandError
from protocol import ProtocolError, encode_request, decode_response

FAKE_CLI = r'''
import json, sys
store = {}
for line in sys.stdin:
    req = json.loads(line)
    cmd = req["command"]
    if cmd == "EXIT":
        print(json.dumps({"version": 1, "ok": True, "message": "bye"}), flush=True)
        break
    if cmd == "SET":
        store[req["key"]] = req["value"]
        result = {"message": "stored"}
    elif cmd == "GET":
        if req["key"] not in store:
            print(json.dumps({"version": 1, "ok": False, "error": "key not found"}), flush=True)
            continue
        result = {"value": store[req["key"]]}
    elif cmd == "DELETE":
        if req["key"] not in store:
            print(json.dumps({"version": 1, "ok": False, "error": "key not found"}), flush=True)
            continue
        del store[req["key"]]
        result = {"message": "deleted"}
    elif cmd == "EXISTS":
        result = {"exists": req["key"] in store}
    elif cmd == "SIZE":
        result = {"size": len(store)}
    elif cmd == "CLEAR":
        store.clear()
        result = {"message": "cleared"}
    elif cmd == "KEYS":
        result = {"keys": sorted(store.keys())}
    else:
        result = {"message": "help"}
    print(json.dumps({"version": 1, "ok": True, **result}), flush=True)
'''

class ProtocolTests(unittest.TestCase):
    def test_request_encoding(self):
        obj = json.loads(encode_request("set", key="a", value="hello world"))
        self.assertEqual(obj, {"version": 1, "command": "SET", "key": "a", "value": "hello world"})

    def test_empty_key_rejected(self):
        with self.assertRaises(ProtocolError):
            encode_request("GET", key="")

    def test_response_validation(self):
        self.assertTrue(decode_response('{"version":1,"ok":true}')['ok'])
        with self.assertRaises(ProtocolError):
            decode_response('not json')

class ControllerTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        script = Path(self.temp.name) / "fake_cli.py"
        script.write_text(textwrap.dedent(FAKE_CLI), encoding="utf-8")
        self.controller = KVController([sys.executable, str(script)], timeout=2, cwd=self.temp.name)

    def tearDown(self):
        self.controller.close(force=True)
        self.temp.cleanup()

    def test_crud_and_persistent_process(self):
        self.controller.set("name", "Ali")
        self.assertEqual(self.controller.get("name")["value"], "Ali")
        self.assertTrue(self.controller.exists("name")["exists"])
        self.assertEqual(self.controller.size()["size"], 1)
        self.controller.delete("name")
        self.assertEqual(self.controller.size()["size"], 0)
        self.assertTrue(self.controller.is_running)

    def test_empty_value_is_supported(self):
        self.controller.set("empty", "")
        self.assertEqual(self.controller.get("empty")["value"], "")

    def test_c_error_is_reported(self):
        with self.assertRaises(CCommandError):
            self.controller.get("missing")

    def test_keys(self):
        self.controller.set("name", "Ali")
        self.controller.set("age", "20")
        self.controller.set("city", "Cairo")
        result = self.controller.keys()
        self.assertTrue(result["ok"])
        self.assertEqual(sorted(result["keys"]), ["age", "city", "name"])

        self.controller.delete("name")
        result = self.controller.keys()
        self.assertEqual(sorted(result["keys"]), ["age", "city"])

        self.controller.clear()
        result = self.controller.keys()
        self.assertEqual(result["keys"], [])

if __name__ == "__main__":
    unittest.main()
