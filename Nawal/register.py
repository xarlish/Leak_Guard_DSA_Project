# register.py - Member 1 (Nawal Aamer)
# Feature 1: register a new user (Admin).

import tkinter as tk

import dialogs
import theme
import widgets
from screens.base import Screen

ROLE_CHOICES = ["Admin", "Security Officer", "Employee"]
ROLE_CODES = {"Admin": "ADMIN", "Security Officer": "OFFICER", "Employee": "EMPLOYEE"}


class RegisterScreen(Screen):
    key = "register"
    title = "Register User"
    icon = "person"
    caption = "Duplicate IDs are rejected in O(1) by the hash map · passwords are stored only as a hash"

    def build(self):
        columns = tk.Frame(self, bg=theme.FACE)
        columns.pack(fill="both", expand=True)

        form_box = widgets.GroupBox(columns, "New user")
        form_box.pack(side="left", fill="y", anchor="n")
        form = form_box.body

        self.id_entry = self.add_row(form, 0, "User ID:", widgets.RetroEntry(form, 26))
        self.name_entry = self.add_row(form, 1, "Full name:", widgets.RetroEntry(form, 26))
        self.role_combo = self.add_row(form, 2, "Role:", widgets.RetroCombo(form, ROLE_CHOICES, 24))
        self.dept_combo = self.add_row(form, 3, "Department:", widgets.RetroCombo(form, [], 24))
        self.level_picker = self.add_row(form, 4, "Clearance:", widgets.LevelPicker(form))
        self.password_entry = self.add_row(form, 5, "Password:", widgets.RetroEntry(form, 26, show="•"))
        self.role_combo.set("Employee")

        buttons = tk.Frame(form, bg=theme.FACE)
        buttons.grid(row=6, column=0, columnspan=2, sticky="e", pady=(14, 0))
        widgets.RetroButton(buttons, "Clear", self.clear_form, width=9).pack(side="right")
        widgets.RetroButton(buttons, "Register", self.on_register_click, icon="person", default=True,
                            width=110).pack(side="right", padx=(0, 8))

        help_box = widgets.GroupBox(columns, "How registration works")
        help_box.pack(side="left", fill="both", expand=True, padx=(14, 0), anchor="n")
        notes = [
            "1.  The ID is looked up in the hash map (std::unordered_map). If it is already there, "
            "the registration is refused at once - O(1) on average.",
            "2.  The password is turned into a 64-bit FNV-1a hash. Only the hash is saved in "
            "data/users.txt; the password itself is never stored.",
            "3.  The new user is placed under their department in the general tree "
            "(first child / next sibling).",
            "4.  Clearance decides which documents they may open: clearance must be at least "
            "the document's security level.",
        ]
        for note in notes:
            widgets.body_label(help_box.body, note, theme.TEXT, wrap=380).pack(anchor="w", pady=(0, 8))

    def add_row(self, form, row, label, widget):
        tk.Label(form, text=label, bg=theme.FACE, fg=theme.TEXT, font=theme.FONT_BODY,
                 anchor="w", width=12).grid(row=row, column=0, sticky="w", pady=5)
        widget.grid(row=row, column=1, sticky="w", pady=5)
        return widget

    def refresh(self):
        response = self.call("DEPTS")
        if response is None:
            return
        names = []
        for row in response.rows:
            names.append(row[0])
        self.dept_combo.set_values(names)

    def clear_form(self):
        self.id_entry.set("")
        self.name_entry.set("")
        self.password_entry.set("")
        self.dept_combo.set("")
        self.role_combo.set("Employee")
        self.level_picker.set(-1)

    def on_register_click(self):
        self.on_register()

    def on_register(self):
        """Sends the form to the C++ UserManager. Returns True if the user was added."""
        role = self.role_combo.get()
        if role not in ROLE_CODES:
            dialogs.show_message(self, "Register User", "Choose a role.", "warning")
            return False
        level = self.level_picker.get()
        if level < 0:
            dialogs.show_message(self, "Register User", "Choose a clearance level.", "warning")
            return False

        response = self.call("REGISTER", self.id_entry.get(), self.name_entry.get(), ROLE_CODES[role],
                             self.dept_combo.get(), level, self.password_entry.get())
        if response is None:
            return False
        if not response.ok:
            dialogs.show_message(self, "Register User", response.message, "error")
            return False
        self.message(response.message)
        dialogs.show_message(self, "Register User", response.message, "info")
        self.clear_form()
        return True
