# Feature 5: the activity log. Admins and officers can read any part of it;
# employees only see their own entries (My Activity).

import tkinter as tk

import theme
import util
import widgets
from screens.base import Screen

LOG_COLUMNS = [("time", "Time", 130), ("user", "User", 70), ("doc", "Doc", 60),
               ("level", "Level", 110), ("action", "Action", 300)]


def describe(entry):
    """A short sentence for one log row: time|user|doc|action|level|target|unauthorized."""
    action = entry[3]
    target = entry[5]
    if action == "SHARE":
        text = "SHARE to " + target
        if entry[6] == "1":
            return text + "   [UNAUTHORIZED]"
        return text + "   [authorized]"
    if action == "DENIED":
        return "DENIED (tried to " + target + ")"
    if target != "-":
        return action + "  " + target
    return action


def log_table_rows(entries):
    rows = []
    tags = []
    for entry in entries:
        level = "-"
        if entry[2] != "-":
            level = util.level_name(entry[4])
        rows.append([util.format_time(entry[0]), entry[1], entry[2], level, describe(entry)])
        if entry[3] == "DENIED" or entry[6] == "1":
            tags.append("bad")
        elif entry[3] == "MARK_LEAKED":
            tags.append("accent")
        elif entry[2] == "-":
            tags.append("muted")
        else:
            tags.append("level" + str(util.level_number(entry[4])))
    return rows, tags


class ActivityLogScreen(Screen):
    key = "activity_log"
    title = "Activity Log"
    icon = "log"
    caption = "Singly linked list with O(1) append · per-document grouping uses insertion sort"

    def build(self):
        box = widgets.GroupBox(self, "Show")
        box.pack(fill="x", pady=(0, 8))
        row = tk.Frame(box.body, bg=theme.FACE)
        row.pack(fill="x")
        widgets.body_label(row, "User ID:").pack(side="left")
        self.user_entry = widgets.RetroEntry(row, 8)
        self.user_entry.pack(side="left", padx=6)
        widgets.RetroButton(row, "User Log", self.on_show_user).pack(side="left")
        widgets.RetroButton(row, "Grouped by Document", self.on_show_user_grouped).pack(side="left", padx=(6, 0))
        widgets.RetroButton(row, "Whole Log", self.on_show_all, icon="log").pack(side="right")
        row2 = tk.Frame(box.body, bg=theme.FACE)
        row2.pack(fill="x", pady=(8, 0))
        widgets.body_label(row2, "Document ID:").pack(side="left")
        self.doc_entry = widgets.RetroEntry(row2, 8)
        self.doc_entry.pack(side="left", padx=6)
        widgets.RetroButton(row2, "Document Log", self.on_show_document).pack(side="left")
        self.make_table()

    def make_table(self):
        self.table = widgets.RetroTable(self, LOG_COLUMNS, height=8)
        self.table.pack(fill="both", expand=True)
        self.count_label = widgets.body_label(self, "", theme.MUTED)
        self.count_label.pack(side="bottom", fill="x", pady=(6, 0), before=self.table)

    def refresh(self):
        self.on_show_all()

    def show(self, command, value, note):
        if value is None:
            response = self.call(command)
        else:
            response = self.call(command, value)
        if response is None:
            return
        if not response.ok:
            self.count_label.configure(text=response.message, fg=theme.BAD_TEXT)
            return
        rows, tags = log_table_rows(response.rows)
        self.table.set_rows(rows, tags)
        self.count_label.configure(text=str(len(rows)) + " entries · " + note, fg=theme.MUTED)

    def on_show_all(self):
        self.show("LOG_ALL", None, "whole log, oldest first")

    def ask_for(self, text):
        self.count_label.configure(text=text, fg=theme.ACCENT)

    def on_show_user(self):
        if self.user_entry.get() == "":
            self.ask_for("Type a user ID first.")
            return
        self.show("LOG_USER", self.user_entry.get(), "linear search of the log for one user")

    def on_show_user_grouped(self):
        if self.user_entry.get() == "":
            self.ask_for("Type a user ID first.")
            return
        self.show("LOG_USER_GROUPED", self.user_entry.get(),
                  "one user's entries grouped by document with insertion sort")

    def on_show_document(self):
        if self.doc_entry.get() == "":
            self.ask_for("Type a document ID first.")
            return
        self.show("LOG_DOC", self.doc_entry.get(), "linear search of the log for one document")


class MyActivityScreen(ActivityLogScreen):
    key = "my_activity"
    title = "My Activity"
    icon = "log"
    caption = "Your own entries only · grouped view uses insertion sort"

    def build(self):
        row = tk.Frame(self, bg=theme.FACE)
        row.pack(fill="x", pady=(0, 8))
        widgets.RetroButton(row, "In Time Order", self.on_time_order, default=True).pack(side="left")
        widgets.RetroButton(row, "Grouped by Document", self.on_grouped).pack(side="left", padx=(6, 0))
        self.make_table()

    def refresh(self):
        self.on_show_mine(False)

    def on_time_order(self):
        self.on_show_mine(False)

    def on_grouped(self):
        self.on_show_mine(True)

    def on_show_mine(self, grouped):
        my_id = self.shell.user["id"]
        if grouped:
            self.show("LOG_USER_GROUPED", my_id, "grouped by document with insertion sort")
        else:
            self.show("LOG_USER", my_id, "in time order")
