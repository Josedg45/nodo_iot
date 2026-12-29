import forwarder

class FakeResponse:
    def __init__(self, status_code):
        self.status_code = status_code
        self.ok = status_code < 400

def test_send_retries_until_accepted(monkeypatch):
    answers = [FakeResponse(503), FakeResponse(429), FakeResponse(200)]
    waits = []

    def fake_post(url, json, timeout):
        return answers.pop(0)

    monkeypatch.setattr(forwarder.requests, "post", fake_post)
    monkeypatch.setattr(forwarder.time, "sleep", waits.append)

    forwarder.send({"seq": 0})

    assert answers == []
    assert waits == [1, 2]
