# Feature 3: set an employee's clearance level (Admin) and show the access rule.

import tkinter as tk

import dialogs
import theme
import util
import widgets
from screens.base import Screen


class ClearanceScreen(Screen):
    key = "clearance"
    title = "Clearance Levels"
    icon = "key"
    caption = "Access rule: clearance ≥ document level — a single O(1) comparison"

    def build(self):
        self.user_levels = {}   # user ID -> level, from the last USERS answer

        columns = tk.Frame(self, bg=theme.FACE)
        columns.pack(fill="both", expand=True)

        box = widgets.GroupBox(columns, "Set clearance")
        box.pack(side="left", fill="y", anchor="n")
        form = box.body
        tk.Label(form, text="User:", bg=theme.FACE, fg=theme.TEXT, font=theme.FONT_BODY, width=10,
                 anchor="w").grid(row=0, column=0, sticky="w", pady=5)
        self.user_combo = widgets.RetroCombo(form, [], 26)
        self.user_combo.grid(row=0, column=1, sticky="w", pady=5)
        self.user_combo.bind_change(self.show_current)
        tk.Label(form, text="Current:", bg=theme.FACE, fg=theme.TEXT, font=theme.FONT_BODY, width=10,
                 anchor="w").grid(row=1, column=0, sticky="w", pady=5)
        self.current_label = widgets.body_label(form, "-", theme.MUTED)
        self.current_label.grid(row=1, column=1, sticky="w", pady=5)
        tk.Label(form, text="New level:", bg=theme.FACE, fg=theme.TEXT, font=theme.FONT_BODY, width=10,
                 anchor="w").grid(row=2, column=0, sticky="w", pady=5)
        self.level_picker = widgets.LevelPicker(form)
        self.level_picker.grid(row=2, column=1, sticky="w", pady=5)
        widgets.RetroButton(form, "Apply", self.on_apply_click, icon="key", default=True,
                            width=90).grid(row=3, column=1, sticky="e", pady=(12, 0))

        # The access rule as a grid: who may open what.
        rule = widgets.GroupBox(columns, "Who may open what")
        rule.pack(side="left", fill="both", expand=True, padx=(14, 0), anchor="n")
        grid = tk.Frame(rule.body, bg=theme.FACE)
        grid.pack(anchor="w")
        tk.Label(grid, text="Clearance ↓   Document →", bg=theme.FACE, fg=theme.MUTED,
                 font=theme.FONT_SMALL).grid(row=0, column=0, padx=(0, 10), pady=4, sticky="w")
        for doc_level in range(4):
            widgets.LevelChip(grid, doc_level).grid(row=0, column=doc_level + 1, padx=4, pady=4)
        for clearance in range(4):
            widgets.LevelChip(grid, clearance).grid(row=clearance + 1, column=0, sticky="w", pady=4)
            for doc_level in range(4):
                if clearance >= doc_level:
                    mark = tk.Label(grid, text="✔ open", bg=theme.FACE, fg=theme.GOOD, font=theme.FONT_BOLD)
                else:
                    mark = tk.Label(grid, text="✖ denied", bg=theme.FACE, fg=theme.BAD_TEXT,
                                    font=theme.FONT_BOLD)
                mark.grid(row=clearance + 1, column=doc_level + 1, padx=4, pady=4)
        widgets.body_label(rule.body,
                           "A refused attempt is written to the activity log as DENIED and adds 5 "
                           "to the user's risk score. Sharing with someone below the document's "
                           "level is allowed but recorded as an UNAUTHORIZED transfer.",
                           theme.TEXT, wrap=430).pack(anchor="w", pady=(12, 0))

    def refresh(self):
        response = self.call("USERS")
        if response is None:
            return
        choices = []
        self.user_levels = {}
        for user in response.rows:
            choices.append(util.make_choice(user[0], user[1]))
            self.user_levels[user[0]] = user[4]
        self.user_combo.set_values(choices)
        self.show_current()

    def show_current(self):
        user_id = util.id_from_choice(self.user_combo.get())
        if user_id in self.user_levels:
            level = self.user_levels[user_id]
            self.current_label.configure(text=util.level_name(level),
                                         fg=theme.LEVEL_COLORS[util.level_number(level)])
        else:
            self.current_label.configure(text="-", fg=theme.MUTED)

    def on_apply_click(self):
        self.on_apply()

    def on_apply(self):
        """Returns True if the clearance was changed."""
        user_id = util.id_from_choice(self.user_combo.get())
        if user_id == "":
            dialogs.show_message(self, "Set Clearance", "Choose a user first.", "info")
            return False
        if self.level_picker.get() < 0:
            dialogs.show_message(self, "Set Clearance", "Choose the new level.", "info")
            return False
        response = self.call("SET_CLEARANCE", user_id, self.level_picker.get())
        if response is None:
            return False
        if not response.ok:
            dialogs.show_message(self, "Set Clearance", response.message, "error")
            return False
        self.message(response.message)
        chosen = self.user_combo.get()
        self.refresh()
        self.user_combo.set(chosen)
        self.show_current()
        return True
