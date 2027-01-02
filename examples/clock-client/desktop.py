"""CYD desktop controller. Network and callback waits run off the Tk thread."""
import os
import re
import secrets
import time
from http.server import HTTPServer
from pathlib import Path
from queue import Queue, Empty
from threading import Thread
import tkinter as tk
from tkinter import ttk, filedialog, messagebox

from clock import Clock
from verify_notification import Receiver


def notify(device, title, message, verify):
    if not message or len(message) > 120 or len(title) > 24:
        raise ValueError("Enter a message up to 120 characters and a title up to 24.")
    data = dict(title=title or "Notification", message=message)
    if not verify:
        return device.request("/api/notify", data)
    with HTTPServer(("", 8080), Receiver) as server:
        server.request_id = secrets.token_hex(12)
        data.update(id=server.request_id, callback_port=8080,
                    callback_path="/clock/answer", duration=60)
        server.receipt = device.request("/api/notify/verify", data)["receipt"]
        server.action = None
        server.timeout = 1
        server.deadline = time.monotonic() + 90
        while not server.action and time.monotonic() < server.deadline:
            server.handle_request()
        return {"confirm": "Confirmed", "decline": "Declined"}.get(server.action, "No verified answer")


def button(parent, label, action, primary=False):
    return ttk.Button(parent, text=label, command=action,
                      style="Primary.TButton" if primary else "TButton")


def credentials(host, code, token):
    code, token = code.strip(), token.strip()
    if not token and len(code) == 64:
        token, code = code, ""
    if code and not re.fullmatch(r"[0-9]{8}", code):
        raise ValueError("Use the eight-digit web code or leave it blank for notifications only.")
    if token and not re.fullmatch(r"[a-fA-F0-9]{64}", token):
        raise ValueError("Paste the 64-character notification token without the header name.")
    if not code and not token:
        raise ValueError("Enter a web code or a notification token.")
    return Clock(host.strip(), code, token.lower())


def entry(parent, secret=False):
    box = tk.Entry(parent, width=10, bg="#202833", fg="#f4f7fb", relief="flat",
                   insertbackground="#ffffff", selectbackground="#236b69", takefocus=True,
                   highlightthickness=2, highlightbackground="#384454",
                   highlightcolor="#56dfc4", show="*" if secret else "")
    box.bind("<Button-1>", lambda event: box.focus_set())
    return box


def field(parent, label, value="", choices=None):
    ttk.Label(parent, text=label).pack(anchor="w", pady=(10, 4))
    if choices is None:
        widget = entry(parent)
        widget.insert(0, value)
    else:
        widget = ttk.Combobox(parent, state="readonly", values=choices)
        if choices:
            widget.current(value)
    widget.pack(fill="x", ipady=6 if choices is None else 0)
    return widget


class Planner:
    def __init__(self, app, tab, resource):
        self.app, self.resource = app, resource
        self.events = resource == "events"
        self.rows = {}
        self.editing = None
        editor = ttk.Frame(tab, width=310, padding=(20, 0, 0, 0))
        editor.pack(side="right", fill="y")
        editor.pack_propagate(False)
        self.heading = ttk.Label(editor, style="Title.TLabel")
        self.heading.pack(anchor="w")
        self.name = field(editor, "Title" if self.events else "Task")
        if self.events:
            self.date = field(editor, "Date   YYYY-MM-DD")
            self.time = field(editor, "Time   HH:MM   ·   Leave blank for all day")
        self.flag = tk.BooleanVar()
        ttk.Checkbutton(editor, text="Show on clock" if self.events else "Completed",
                        variable=self.flag).pack(anchor="w", pady=12)
        button(editor, "Save", self.save, True).pack(fill="x")
        button(editor, "New", self.reset).pack(fill="x", pady=6)
        self.remove = button(editor, "Delete", self.delete)
        self.remove.pack(fill="x")
        bar = ttk.Frame(tab)
        bar.pack(fill="x", pady=(0, 8))
        self.summary = ttk.Label(bar, style="Title.TLabel")
        self.summary.pack(side="left")
        button(bar, "Refresh", self.refresh).pack(side="right")
        tree = self.tree = ttk.Treeview(tab, columns=("status", "name"), show="headings",
                                        selectmode="browse")
        tree.heading("status", text="Date and time" if self.events else "Status")
        tree.heading("name", text="Event" if self.events else "Task")
        tree.column("status", width=160 if self.events else 90, stretch=False)
        tree.column("name", width=220)
        tree.pack(fill="both", expand=True)
        tree.bind("<<TreeviewSelect>>", self.select)
        self.reset()

    def reset(self, row=None):
        self.editing = row
        if not row:
            self.tree.selection_remove(*self.tree.selection())
        self.heading.config(text=("Edit " if row else "New ") + ("event" if self.events else "task"))
        self.remove.config(state="normal" if row else "disabled")
        row = row or {}
        self.flag.set(row.get("showOnClock" if self.events else "done", self.events))
        for key in (["title", "date", "time"] if self.events else ["text"]):
            widget = self.name if key in ("title", "text") else getattr(self, key)
            widget.delete(0, "end")
            widget.insert(0, row.get(key, self.app.today if key == "date" else ""))

    def select(self, event):
        selected = self.tree.selection()
        if selected:
            self.reset(self.rows[selected[0]])

    def render(self, data):
        if self.events:
            self.app.today = data["today"]
            data = sorted(data["events"], key=lambda r: (r["date"], r["time"]))
        self.tree.delete(*self.tree.get_children())
        self.rows.clear()
        for row in data:
            if row["version"] == "0":
                continue
            if self.events:
                values = (row["date"] + "  " + (row["time"] or "All day"), row["title"])
            else:
                values = ("Done" if row["done"] else "Open", row["text"])
            self.rows[self.tree.insert("", "end", values=values)] = row
        self.summary.config(text=f"{'Events' if self.events else 'To-dos'}   {len(self.rows)} / {len(data)}")
        self.reset()

    def refresh(self):
        self.app.run("Refreshing…", lambda: self.app.device.request("/api/" + self.resource), self.render)

    def delete(self):
        if self.editing and messagebox.askyesno("Delete item", "Delete this item from the clock?"):
            self.save(True)

    def save(self, delete=False):
        fields = {"op": "delete" if delete else "update" if self.editing else "create"}
        if self.editing:
            for key in ("slot", "version"):
                fields[key] = self.editing[key]
        if not delete:
            name = self.name.get().strip()
            if not name or len(name.encode()) > (80 if self.events else 120):
                return messagebox.showerror("Check text", "Enter 1–80 UTF-8 bytes for events or 1–120 for tasks.")
            if self.events:
                fields.update(title=name, date=self.date.get().strip(),
                              time=self.time.get().strip(), showOnClock=self.flag.get())
            else:
                fields.update(text=name, done=self.flag.get())
        def saved(result):
            self.reset()
            self.refresh()
        self.app.run("Saving…", lambda: self.app.device.save(self.resource, **fields), saved)


class App:
    def __init__(self, root):
        self.root, self.today = root, ""
        root.title("CYD  /  Clock control")
        root.geometry("1000x760")
        root.minsize(850, 710)
        style = ttk.Style()
        style.theme_use("clam")
        bg, panel, white, orange = "#10151d", "#242e3b", "#f4f7fb", "#56dfc4"
        style.configure(".", background=bg, foreground=white, fieldbackground=panel,
                        bordercolor=panel, lightcolor=panel, darkcolor=panel, padding=2)
        style.configure("Title.TLabel", font=("Helvetica", 16, "bold"))
        style.configure("TButton", background=panel, padding=(12, 8))
        style.map("TButton", background=[("active", "#474c54")])
        style.configure("Primary.TButton", background=orange, foreground=bg)
        style.map("Primary.TButton", background=[("active", "#87efd9")])
        style.configure("TNotebook.Tab", padding=(16, 10))
        style.map("TNotebook.Tab", background=[("selected", panel)], foreground=[("selected", orange)])
        style.configure("Treeview", rowheight=36)
        style.configure("Treeview.Heading", background=panel, padding=8)
        style.map("Treeview", background=[("selected", "#205957")], foreground=[("selected", white)])
        style.configure("Hint.TLabel", foreground="#abbacd")
        style.configure("TNotebook", borderwidth=0)
        style.map("TCombobox", fieldbackground=[("readonly", panel)], foreground=[("readonly", white)])
        style.map("TCheckbutton", background=[("active", panel)])
        root.option_add("*TCombobox*Listbox.background", panel)
        root.option_add("*TCombobox*Listbox.foreground", white)
        root.option_add("*insertBackground", white)
        frame = ttk.Frame(root, padding=14)
        frame.pack(fill="both", expand=True)
        top = ttk.Frame(frame)
        top.pack(fill="x")
        ttk.Label(top, text="CYD Clock", style="Title.TLabel").pack(side="left")
        self.connect_button = button(top, "Connect", self.connect, True)
        self.connect_button.pack(side="right")
        self.mode = ttk.Label(top, text="Offline", style="Hint.TLabel")
        self.mode.pack(side="right", padx=16)
        form = ttk.Frame(frame)
        form.pack(fill="x", pady=(12, 4))
        for col, (key, label, weight) in enumerate([
                ("HOST", "Clock IP or hostname", 2), ("CODE", "Web code", 1),
                ("TOKEN", "Notification token", 4)]):
            form.columnconfigure(col, weight=weight)
            ttk.Label(form, text=label, style="Hint.TLabel").grid(row=0, column=col, sticky="w")
            box = entry(form, key != "HOST")
            box.insert(0, os.getenv("CLOCK_" + key, ""))
            box.grid(row=1, column=col, sticky="ew", ipady=7, padx=(0, 10))
            setattr(self, key.lower(), box)
        self.reveal = tk.BooleanVar()
        def reveal():
            for box in (self.code, self.token):
                box.config(show="" if self.reveal.get() else "*")
        ttk.Checkbutton(form, text="Show", variable=self.reveal, command=reveal).grid(row=1, column=3)
        self.status = ttk.Label(frame, text="Use the web code for full access or a token for notifications only.",
                                foreground=orange)
        self.status.pack(anchor="w", pady=8)
        self.host.focus_set()
        self.frame = frame
        self.welcome = ttk.Frame(frame, padding=(20, 38))
        self.welcome.pack(fill="both", expand=True)
        ttk.Label(self.welcome, text="Connect your clock", style="Title.TLabel").pack(anchor="w")
        ttk.Label(self.welcome, text="On the same Wi-Fi network, enter the address shown in Settings → Weather.",
                  style="Hint.TLabel").pack(anchor="w", pady=(6, 24))
        for title, hint in [
                ("01    Full access", "Enter the eight-digit web code to manage tasks, events, weather, sounds and GIFs."),
                ("02    Notifications only", "Leave Web code blank and paste the persistent token from the clock’s web interface.")]:
            ttk.Label(self.welcome, text=title, foreground=orange).pack(anchor="w", pady=(12, 4))
            ttk.Label(self.welcome, text=hint, background=panel, padding=16).pack(fill="x")
        self.book = None
        self.busy = False
        self.queue = Queue()
        root.after(70, self.poll)

    def run(self, label, operation, callback=None):
        if self.busy:
            self.root.bell()
            return
        if self.book and self.inputs() != self.session_inputs:
            self.status.config(text="Connection details changed. Disconnect and reconnect to apply.")
            return
        self.busy = True
        self.status.config(text=label)
        self.connect_button.config(state="disabled")
        def worker():
            try:
                self.queue.put((operation(), callback, None))
            except Exception as exc:
                self.queue.put((None, None, str(exc)))
        Thread(target=worker, daemon=True).start()

    def poll(self):
        self.root.after(70, self.poll)
        try:
            result, callback, error = self.queue.get_nowait()
        except Empty:
            return
        self.connect_button.config(state="normal")
        self.busy = False
        if error is not None:
            self.status.config(text="Request failed. Refresh before retrying a write.")
            messagebox.showerror("Clock request failed", error)
            return
        self.status.config(text=result if isinstance(result, str) else "Connected  ·  " + self.device.host)
        if callback:
            callback(result)

    def inputs(self):
        return self.host.get().strip(), self.code.get().strip(), self.token.get().strip()

    def connect(self):
        if self.book:
            self.book.destroy()
            self.book = None
            self.device = None
            self.welcome.pack(fill="both", expand=True)
            self.mode.config(text="Offline")
            self.session_inputs = None
            self.connect_button.config(text="Connect")
            self.status.config(text="Disconnected")
            return
        try:
            self.session_inputs = self.inputs()
            self.device = credentials(*self.session_inputs)
        except ValueError as exc:
            return messagebox.showerror("Connection details", str(exc))
        if not self.device.code:
            self.connected(None)
            return
        def load():
            return [self.device.request(path) for path in ("/state", "/api/todos", "/api/events")]
        self.run("Connecting…", load, self.connected)

    def tab(self, name):
        page = ttk.Frame(self.book, padding=12)
        self.book.add(page, text=name)
        return page

    def connected(self, data):
        self.connect_button.config(text="Disconnect")
        self.welcome.pack_forget()
        self.book = ttk.Notebook(self.frame)
        self.book.pack(fill="both", expand=True)
        if data is None:
            self.mode.config(text="Notifications only")
            self.status.config(text="Token ready · The clock checks it when you send a message.")
            self.notifications()
            return
        self.mode.config(text="Full access")
        state, tasks, events = data
        self.todos = Planner(self, self.tab("To-dos"), "todos")
        self.todos.render(tasks)
        self.events = Planner(self, self.tab("Calendar"), "events")
        self.events.render(events)
        self.notifications()
        page = self.tab("Weather")
        current = ttk.Label(page, text=state["city"], style="Title.TLabel")
        current.pack(anchor="w")
        country = field(page, "Country", 0, ["Keep current location"] + state["countries"])
        city = field(page, "City", 0, [])
        units = {k: field(page, label, state[k], options) for k, label, options in
                 [("temp","Temperature",["°C","°F"]), ("wind","Wind",["km/h","mph"]),
                  ("press","Pressure",["hPa","inHg"])]}
        def load_cities(event):
            i = country.current()-1
            city.set("")
            city.config(values=[])
            if i >= 0:
                self.run("Loading cities…", lambda: self.device.request(f"/cities?country={i}"),
                         lambda text: city.config(values=text.splitlines()))
        country.bind("<<ComboboxSelected>>", load_cities)
        def save_weather():
            params = {key: widget.current() for key, widget in units.items()}
            if country.current() > 0:
                if city.current() < 0:
                    return messagebox.showerror("Location", "Choose a city.")
                params.update(country=country.current()-1, city=city.current())
            def saved(result):
                if "city" in params:
                    current.config(text=city.get())
            self.run("Saving weather…", lambda: self.device.request("/weather", params, form=True), saved)
        button(page, "Save weather", save_weather, True).pack(anchor="w", pady=12)
        page = self.tab("Sound & GIF")
        sound = field(page, "Sound for all three alarms", state["alarmSound"], [s["name"] for s in state["sounds"]])
        def save_sound():
            params = {"sound": sound.current()}
            self.run("Saving sound…", lambda: self.device.request("/alarm-sound", params, form=True))
        button(page, "Save sound", save_sound).pack(anchor="w", pady=14)
        ttk.Separator(page).pack(fill="x", pady=15)
        ttk.Label(page, text=f"Custom GIF   ·   {state['limit']} bytes maximum").pack(anchor="w")
        def upload():
            path = filedialog.askopenfilename(filetypes=[("GIF", "*.gif")])
            if not path:
                return
            file = Path(path)
            if not 14 <= file.stat().st_size <= state["limit"]:
                return messagebox.showerror("GIF", "File size exceeds the clock's limits.")
            if messagebox.askyesno("Replace animation", f"Upload {file.name} to the clock?"):
                self.run("Uploading…", lambda: self.device.request("/gif", file.read_bytes()))
        button(page, "Choose GIF…", upload, True).pack(anchor="w", pady=10)


    def notifications(self):
        page = self.tab("Notifications")
        ttk.Label(page, text="Send to clock", style="Title.TLabel").pack(anchor="w")
        method = "Notification token" if self.device.token else "Web code"
        ttk.Label(page, text=f"{self.device.host}   ·   {method}", style="Hint.TLabel").pack(anchor="w")
        title = field(page, "Title   ·   24 characters", "Home")
        message = field(page, "Message   ·   120 characters")
        verify = tk.BooleanVar()
        ttk.Checkbutton(page, text="Wait for Confirm or Decline on the clock (TCP 8080)", variable=verify).pack(anchor="w", pady=16)
        def send():
            args = self.device, title.get(), message.get(), verify.get()
            self.run("Waiting for a response (up to 90 seconds)…" if args[-1] else "Sending…",
                     lambda: notify(*args))
        button(page, "Send notification", send, True).pack(anchor="w")


if __name__ == "__main__":
    window = tk.Tk()
    App(window)
    window.mainloop()
