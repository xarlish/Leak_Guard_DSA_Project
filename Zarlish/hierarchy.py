# Feature 3: the department hierarchy (general tree).
# Everyone allowed here can view it and count employees; only the Admin can
# add departments and move employees.

import tkinter as tk
from tkinter import ttk

import dialogs
import pixel_icons
import theme
import util
import widgets
from screens.base import Screen


class HierarchyScreen(Screen):
    key = "hierarchy"
    title = "Department Hierarchy"
    icon = "tree"
    caption = "General tree (first child / next sibling) · display and counting use recursion"

    def build(self):
        columns = tk.Frame(self, bg=theme.FACE)
        columns.pack(fill="both", expand=True)

        # ----- left: the tree -----
        tree_box = widgets.GroupBox(columns, "Organization")
        tree_box.pack(side="left", fill="both", expand=True)
        holder = widgets.BevelFrame(tree_box.body, "sunken", theme.FIELD)
        holder.pack(fill="both", expand=True)
        self.tree = ttk.Treeview(holder.inner, show="tree", style="Retro.Treeview", selectmode="browse")
        scroll = ttk.Scrollbar(holder.inner, orient="vertical", command=self.tree.yview,
                               style="Retro.Vertical.TScrollbar")
        self.tree.configure(yscrollcommand=scroll.set)
        scroll.pack(side="right", fill="y")
        self.tree.pack(side="left", fill="both", expand=True)
        for level in range(4):
            self.tree.tag_configure("level" + str(level), foreground=theme.LEVEL_COLORS[level])
        self.tree.tag_configure("dept", foreground=theme.ACCENT2)
        self.tree.tag_configure("bad", foreground=theme.BAD_TEXT)
        self.dept_icon = pixel_icons.get_icon("tree", 1)
        self.person_icon = pixel_icons.get_icon("person", 1)

        # ----- right: actions -----
        side = tk.Frame(columns, bg=theme.FACE, width=330)
        side.pack(side="left", fill="y", padx=(14, 0))

        count_box = widgets.GroupBox(side, "Count employees (recursive)")
        count_box.pack(fill="x")
        row = tk.Frame(count_box.body, bg=theme.FACE)
        row.pack(fill="x")
        self.count_combo = widgets.RetroCombo(row, [], 22)
        self.count_combo.pack(side="left")
        widgets.RetroButton(row, "Count", self.on_count).pack(side="left", padx=(6, 0))
        self.count_label = widgets.body_label(count_box.body, "Choose a department.", theme.MUTED, wrap=300)
        self.count_label.pack(fill="x", pady=(8, 0))

        self.dept_name_entry = None
        self.parent_combo = None
        self.user_combo = None
        self.move_dept_combo = None
        if not self.is_admin():
            widgets.body_label(side, "Only the Admin can add departments or move employees.",
                               theme.MUTED, wrap=300).pack(fill="x", pady=(14, 0))
            return

        add_box = widgets.GroupBox(side, "Add a department")
        add_box.pack(fill="x", pady=(12, 0))
        form = add_box.body
        self.dept_name_entry = self.add_row(form, 0, "Name:", widgets.RetroEntry(form, 18))
        self.parent_combo = self.add_row(form, 1, "Inside:", widgets.RetroCombo(form, [], 16))
        widgets.RetroButton(form, "Add", self.on_add_department, icon="tree").grid(
            row=1, column=2, sticky="w", padx=(6, 0))

        move_box = widgets.GroupBox(side, "Assign / move an employee")
        move_box.pack(fill="x", pady=(12, 0))
        form = move_box.body
        self.user_combo = self.add_row(form, 0, "Employee:", widgets.RetroCombo(form, [], 16))
        self.move_dept_combo = self.add_row(form, 1, "To:", widgets.RetroCombo(form, [], 16))
        widgets.RetroButton(form, "Move", self.on_assign, icon="users").grid(row=1, column=2, sticky="w",
                                                                            padx=(6, 0))

    def add_row(self, form, row, label, widget):
        tk.Label(form, text=label, bg=theme.FACE, fg=theme.TEXT, font=theme.FONT_BODY, width=9,
                 anchor="w").grid(row=row, column=0, sticky="w", pady=4)
        widget.grid(row=row, column=1, sticky="w", pady=4)
        return widget

    def refresh(self):
        response = self.call("HIERARCHY")
        if response is None:
            return
        self.fill_tree(response.rows)

        response = self.call("DEPTS")
        if response is None:
            return
        names = []
        for row in response.rows:
            names.append(row[0])
        self.count_combo.set_values(["Organization"] + names)
        if self.parent_combo is not None:
            self.parent_combo.set_values(["Organization"] + names)
            self.move_dept_combo.set_values(names)

        if self.user_combo is not None:
            response = self.call("DIRECTORY")
            if response is None:
                return
            choices = []
            for user in response.rows:
                choices.append(util.make_choice(user[0], user[1]))
            self.user_combo.set_values(choices)

    def fill_tree(self, rows):
        """rows: depth|DEPT|name|count  or  depth|EMP|id|name|ROLE|level|blocked.
        The rows come in the order the C++ recursion visited them, so each row's
        parent is the last row seen one level higher."""
        for item in self.tree.get_children():
            self.tree.delete(item)
        last_at_depth = {}
        for row in rows:
            depth = int(row[0])
            parent = ""
            if depth > 0 and (depth - 1) in last_at_depth:
                parent = last_at_depth[depth - 1]

            if row[1] == "DEPT":
                people = " people"
                if row[3] == "1":
                    people = " person"
                text = "  " + row[2] + "   (" + row[3] + people + ")"
                item = self.tree.insert(parent, "end", text=text, image=self.dept_icon, open=True,
                                        tags=("dept",))
            else:
                text = ("  " + row[2] + "   " + row[3] + "  ·  " + util.role_name(row[4]) + "  ·  " +
                        util.level_name(row[5]))
                tag = "level" + str(util.level_number(row[5]))
                if row[6] == "1":
                    text = text + "   [BLOCKED]"
                    tag = "bad"
                item = self.tree.insert(parent, "end", text=text, image=self.person_icon, tags=(tag,))
            last_at_depth[depth] = item

    def on_count(self):
        name = self.count_combo.get()
        if name == "":
            dialogs.show_message(self, "Count Employees", "Choose a department first.", "info")
            return
        response = self.call("COUNT", name)
        if response is None:
            return
        if not response.ok:
            self.count_label.configure(text=response.message, fg=theme.BAD_TEXT)
            return
        word = " people"
        if response.message == "1":
            word = " person"
        self.count_label.configure(text=name + " has " + response.message + word +
                                   " (including sub-departments).", fg=theme.TEXT)

    def on_add_department(self):
        response = self.call("ADD_DEPT", self.dept_name_entry.get(), self.parent_combo.get())
        if response is None:
            return
        if not response.ok:
            dialogs.show_message(self, "Add Department", response.message, "error")
            return
        self.message(response.message)
        self.dept_name_entry.set("")
        self.refresh()

    def on_assign(self):
        user_id = util.id_from_choice(self.user_combo.get())
        if user_id == "" or self.move_dept_combo.get() == "":
            dialogs.show_message(self, "Move Employee", "Choose an employee and a department.", "info")
            return
        response = self.call("ASSIGN_DEPT", user_id, self.move_dept_combo.get())
        if response is None:
            return
        if not response.ok:
            dialogs.show_message(self, "Move Employee", response.message, "error")
            return
        self.message(response.message)
        self.refresh()
