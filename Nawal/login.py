# login.py - Member 1 (Nawal Aamer)
# Feature 1: the Log On window. The ID and password are checked by the C++
# UserManager (hash map lookup + password hash).

import tkinter as tk

import dialogs
import pixel_icons
from bridge_client import BridgeError
import theme
import widgets


class LoginWindow:

    def __init__(self, root, client, on_success, on_quit=None):
        self.root = root
        self.client = client
        self.on_success = on_success
        self.on_quit = on_quit

        self.desktop = widgets.Desktop(root, with_window=False)
        self.desktop.pack(fill="both", expand=True)
        self.desktop.taskbar.set_task("Log On", "key")

        # The log-on dialog, in the middle of the desktop.
        box = widgets.BevelFrame(self.desktop.canvas, "raised", theme.FACE, padding=2)
        box.place(relx=0.5, rely=0.45, anchor="center")

        title_bar = widgets.TitleBar(box.inner, "Log On to ILDS", "key", on_close=self.quit,
                                     height=24, font_size=10)
        title_bar.configure(width=440)
        title_bar.pack(fill="x")

        body = tk.Frame(box.inner, bg=theme.FACE, padx=20, pady=16)
        body.pack(fill="both")

        hero = tk.Frame(body, bg=theme.FACE)
        hero.pack(fill="x", pady=(0, 14))
        self.big_shield = pixel_icons.get_icon("shield", 4)
        tk.Label(hero, image=self.big_shield, bg=theme.FACE).pack(side="left", padx=(0, 16))
        words = tk.Frame(hero, bg=theme.FACE)
        words.pack(side="left")
        tk.Label(words, text="Information Leak\nDetection", bg=theme.FACE, fg=theme.ACCENT2,
                 font=theme.heading_font(20), justify="left", anchor="w").pack(anchor="w")
        widgets.body_label(words, "Security Officer Management System", theme.MUTED).pack(anchor="w", pady=(2, 0))

        form = tk.Frame(body, bg=theme.FACE)
        form.pack(fill="x")
        tk.Label(form, text="User ID:", underline=0, bg=theme.FACE, fg=theme.TEXT,
                 font=theme.FONT_BODY, width=10, anchor="w").grid(row=0, column=0, sticky="w", pady=4)
        self.id_entry = widgets.RetroEntry(form, 28)
        self.id_entry.grid(row=0, column=1, sticky="we", pady=4)
        tk.Label(form, text="Password:", underline=0, bg=theme.FACE, fg=theme.TEXT,
                 font=theme.FONT_BODY, width=10, anchor="w").grid(row=1, column=0, sticky="w", pady=4)
        self.password_entry = widgets.RetroEntry(form, 28, show="•")
        self.password_entry.grid(row=1, column=1, sticky="we", pady=4)
        form.columnconfigure(1, weight=1)

        buttons = tk.Frame(body, bg=theme.FACE)
        buttons.pack(fill="x", pady=(12, 0))
        widgets.RetroButton(buttons, "Quit", self.quit, width=9).pack(side="right")
        widgets.RetroButton(buttons, "Log In", self.on_click_login, default=True,
                            width=9).pack(side="right", padx=(0, 8))

        hint = widgets.BevelFrame(body, "sunken", theme.FIELD)
        hint.pack(fill="x", pady=(16, 0))
        self.key_icon = pixel_icons.get_icon("key", 1)
        tk.Label(hint.inner, image=self.key_icon, text="  Demo logins", compound="left",
                 bg=theme.FIELD, fg=theme.ACCENT, font=theme.FONT_BOLD).pack(side="left", padx=(8, 6), pady=6)
        tk.Label(hint.inner, text="A01 admin123 · S01–S03 officer123 · E01–E12 emp123",
                 bg=theme.FIELD, fg=theme.TEXT, font=theme.FONT_SMALL).pack(side="left", pady=6, padx=(0, 8))

        self.id_entry.bind_enter(self.on_click_login)
        self.password_entry.bind_enter(self.on_click_login)
        self.id_entry.focus()

    def on_click_login(self):
        self.try_login(self.id_entry.get(), self.password_entry.get())

    def try_login(self, user_id, password):
        """Asks the C++ code to check the login. Returns True on success."""
        try:
            response = self.client.send("LOGIN", user_id, password)
        except BridgeError as error:
            # The engine stopped: say so, start it again, and let the user retry.
            dialogs.show_message(self.root, "ILDS Engine Stopped",
                                 str(error) + "\n\nIt has been restarted. Please log on again.", "error")
            self.client.stop()
            try:
                self.client.start()
            except BridgeError as start_error:
                dialogs.show_message(self.root, "ILDS Engine", str(start_error), "error")
            return False
        if not response.ok:
            dialogs.show_message(self.root, "Log On Failed", response.message, "error")
            self.password_entry.set("")
            self.password_entry.focus()
            return False
        self.on_success(response.rows[0])
        return True

    def quit(self):
        if self.on_quit is not None:
            self.on_quit()

    def destroy(self):
        self.desktop.destroy()
