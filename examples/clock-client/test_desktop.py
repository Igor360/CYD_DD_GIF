"""Headless smoke tests for the desktop handlers."""
import unittest
from unittest.mock import Mock, patch
from desktop import Planner, App, notify, credentials


class DesktopTests(unittest.TestCase):
    def test_token_only(self):
        app = App.__new__(App)
        app.book = None
        app.inputs = Mock(return_value=("clock.local", "", "ab"*32))
        app.connected = Mock()
        with patch("clock.Clock.request") as request:
            app.connect()
            request.assert_not_called()
        app.connected.assert_called_once_with(None)
        self.assertEqual(app.device.token, "ab"*32)
        with self.assertRaises(ValueError):
            app.device.request("/api/events")

    def test_credentials(self):
        self.assertEqual(credentials("clock.local", "AB"*32, "").token, "ab"*32)
        for code, token in [("", ""), ("1234", ""), ("", "x"*64)]:
            with self.assertRaises(ValueError):
                credentials("clock.local", code, token)

    @patch("clock.http.client.HTTPConnection")
    def test_mixed_auth(self, connection):
        device = credentials("clock.local", "01234567", "ab"*32)
        conn = connection.return_value
        conn.getresponse.return_value.status = 200
        for path in ("/api/notify", "/api/notify/verify", "/api/todos", "/api/events", "/state"):
            device.request(path, {} if "notify" in path else None)
            headers = conn.request.call_args.args[3]
            if "notify" in path:
                self.assertEqual(headers["X-Notify-Token"], "ab"*32)
                self.assertNotIn("X-Clock-Code", headers)
            else:
                self.assertEqual(headers, {"X-Clock-Code": "01234567"})

    def test_event_edit(self):
        form = Planner.__new__(Planner)
        form.app = Mock()
        form.events, form.resource = True, "events"
        form.editing = dict(slot=5, version="17")
        form.flag = Mock()
        form.flag.get.return_value = False
        for name, value in (("name","Кава"), ("date","2027-01-03"), ("time","12:00")):
            widget = Mock()
            widget.get.return_value = value
            setattr(form,name,widget)
        form.save()
        form.app.run.call_args.args[1]()
        form.app.device.save.assert_called_once_with("events", op="update", slot=5,
            version="17", title="Кава", time="12:00", date="2027-01-03", showOnClock=False)

    def test_notify(self):
        device = Mock()
        notify(device,"Hi","Meeting",False)
        device.request.assert_called_once_with("/api/notify",dict(title="Hi", message="Meeting"))

    @patch("desktop.messagebox.showerror")
    def test_failure(self, show):
        app = App.__new__(App)
        app.root, app.status, app.queue, app.connect_button = Mock(), Mock(), Mock(), Mock()
        app.busy = True
        app.queue.get_nowait.return_value = None,None,"HTTP 403"
        app.poll()
        self.assertFalse(app.busy)
        app.connect_button.config.assert_called_once_with(state="normal")
        show.assert_called_once()


if __name__ == "__main__":
    unittest.main()
