# users.py - Member 1 (Nawal Aamer)
# Feature 1: list, search and delete users (Admin).

import tkinter as tk

import dialogs
import theme
import util
import widgets
from screens.base import Screen


class UsersScreen(Screen):
    key = "users"
    title = "All Users"
    icon = "users"
    caption = "Users kept in a hash map (O(1) lookup by ID) · search by name is a linear search"

    def build(self):
        bar = tk.Frame(self, bg=theme.FACE)
        bar.pack(fill="x", pady=(0, 8))
        widgets.body_label(bar, "Search by name:").pack(side="left")
        self.search_entry = widgets.RetroEntry(bar, 24)
        self.search_entry.pack(side="left", padx=8)
        self.search_entry.bind_enter(self.on_search)
        widgets.RetroButton(bar, "Search", self.on_search, icon="trace", default=True).pack(side="left")
        widgets.RetroButton(bar, "Show All", self.on_show_all).pack(side="left", padx=(6, 0))

        self.table = widgets.RetroTable(self, [("id", "ID", 70), ("name", "Name", 190),
                                               ("role", "Role", 140), ("dept", "Department", 150),
                                               ("level", "Clearance", 120), ("status", "Status", 90)],
                                        height=8)
        self.table.pack(fill="both", expand=True)

        footer = tk.Frame(self, bg=theme.FACE)
        footer.pack(side="bottom", fill="x", pady=(8, 0), before=self.table)
        self.count_label = widgets.body_label(footer, "", theme.MUTED)
        self.count_label.pack(side="left")
        widgets.RetroButton(footer, "Delete User…", self.on_delete, icon="error").pack(side="right")

    def refresh(self):
        self.on_show_all()

    def on_show_all(self):
        self.search_entry.set("")
        response = self.call("USERS")
        if response is None:
            return
        self.fill(response.rows)

    def on_search(self):
        text = self.search_entry.get()
        if text == "":
            self.on_show_all()
            return
        response = self.call("USER_SEARCH", text)
        if response is None:
            return
        self.fill(response.rows)
        self.message(str(len(response.rows)) + " user(s) found by linear search.")

    def fill(self, user_rows):
        """user_rows: id|name|ROLE|department|level|blocked"""
        rows = []
        tags = []
        for user in user_rows:
            status = "active"
            tag = "level" + str(util.level_number(user[4]))
            if user[5] == "1":
                status = "BLOCKED"
                tag = "bad"
            rows.append([user[0], user[1], util.role_name(user[2]), user[3], util.level_name(user[4]), status])
            tags.append(tag)
        self.table.set_rows(rows, tags)
        self.count_label.configure(text=str(len(rows)) + " users shown")

    def on_delete(self):
        selected = self.table.selected_values()
        if selected is None:
            dialogs.show_message(self, "Delete User", "Select a user in the table first.", "info")
            return
        question = ("Delete " + selected[0] + " (" + selected[1] + ")?\n\n"
                    "This also removes the user from the department tree and removes every "
                    "transfer to or from this user from the leak graph.")
        if not dialogs.ask_yes_no(self, "Delete User", question):
            return
        response = self.call("DELETE_USER", selected[0])
        if response is None:
            return
        if not response.ok:
            dialogs.show_message(self, "Delete User", response.message, "error")
            return
        self.message(response.message)
        self.refresh()
