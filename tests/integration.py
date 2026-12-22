import json
import subprocess
import sys
import time
from urllib.request import build_opener, ProxyHandler
from urllib.error import HTTPError

http = build_opener(ProxyHandler({}))
app = subprocess.Popen([sys.argv[1], "--headless"], stdout=subprocess.PIPE, text=True)
try:
    url = app.stdout.readline().strip()
    assert url.startswith("http://127.0.0.1:")
    def read(route):
        with http.open(url + route, timeout=4) as response:
            return response.read()
    assert b"PulseWatch" in read("")
    for route in ["ram?t=101", "ram?t=-1", "quit", "ram?t="]:
        try:
            read(route)
            raise AssertionError(route)
        except HTTPError as error:
            assert error.code == 404
    first = json.loads(read("ram?t=0"))
    assert first["warning"] and 0 <= first["available"] <= first["total"]
    time.sleep(1.1)
    second = json.loads(read("ram?t=80"))
    assert second["time"] > first["time"]
    percent = 100 * (1 - second["available"]/second["total"])
    assert abs(percent-second["percent"]) < 0.00001
    assert second["warning"] == (percent >= 80)
    print(second)
    with http.open(url+"quit", data=b"", timeout=4) as response:
        assert response.status == 200
    assert app.wait(4) == 0
finally:
    if app.poll() is None:
        app.kill()
        app.wait()
