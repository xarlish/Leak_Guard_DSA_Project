# documents.py - Member 1 (Nawal Aamer)
# Feature 2: search, sort, add and delete documents.
# Admins can change documents; Security Officers can only look.

import tkinter as tk

import dialogs
import theme
import util
import widgets
from screens.base import Screen


def document_table_rows(doc_rows):
    """DOC rows (id|title|owner|level|leaked|holder|leakedAt) -> table rows and tags."""
    rows = []
    tags = []
    for doc in doc_rows:
        status = "ok"
        tag = "level" + str(util.level_number(doc[3]))
        if doc[4] == "1":
            status = "LEAKED (found with " + doc[5] + ")"
            tag = "bad"
        rows.append([doc[0], doc[1], doc[2], util.level_name(doc[3]), status])
        tags.append(tag)
    return rows, tags


class DocumentsScreen(Screen):
    key = "documents"
    title = "Documents"
    icon = "doc"
    caption = "Search by ID: binary search tree · by title: binary search on a sorted array · sorting: merge sort"

    def build(self):
        self.sort_key = "title"

        search = widgets.GroupBox(self, "Find a document")
        search.pack(fill="x", pady=(0, 8))
        row = tk.Frame(search.body, bg=theme.FACE)
        row.pack(fill="x")
        widgets.body_label(row, "By ID (BST):").pack(side="left")
        self.id_entry = widgets.RetroEntry(row, 8)
        self.id_entry.pack(side="left", padx=6)
        self.id_entry.bind_enter(self.on_search_id)
        widgets.RetroButton(row, "Search", self.on_search_id).pack(side="left")

        widgets.body_label(row, "By title (binary search):").pack(side="left", padx=(18, 0))
        self.title_entry = widgets.RetroEntry(row, 16)
        self.title_entry.pack(side="left", padx=6)
        self.title_entry.bind_enter(self.on_search_title)
        widgets.RetroButton(row, "Search", self.on_search_title).pack(side="left")

        sort_row = tk.Frame(search.body, bg=theme.FACE)
        sort_row.pack(fill="x", pady=(8, 0))
        widgets.body_label(sort_row, "Sort all documents (merge sort):").pack(side="left")
        widgets.RetroButton(sort_row, "By Title", self.on_sort_title).pack(side="left", padx=(8, 0))
        widgets.RetroButton(sort_row, "By Level", self.on_sort_level).pack(side="left", padx=(6, 0))

        self.table = widgets.RetroTable(self, [("id", "ID", 60), ("title", "Title", 250), ("owner", "Owner", 70),
                                               ("level", "Level", 120), ("status", "Status", 200)], height=8)
        self.table.pack(fill="both", expand=True)

        footer = tk.Frame(self, bg=theme.FACE)
        footer.pack(side="bottom", fill="x", pady=(8, 0), before=self.table)
        self.info_label = widgets.body_label(footer, "", theme.MUTED)
        self.info_label.pack(side="left")

        self.add_button = None
        self.delete_button = None
        if self.is_admin():
            self.delete_button = widgets.RetroButton(footer, "Delete…", self.on_delete, icon="error")
            self.delete_button.pack(side="right")
            self.add_button = widgets.RetroButton(footer, "Add Document…", self.on_add_click, icon="doc",
                                                  default=True)
            self.add_button.pack(side="right", padx=(0, 6))

    def refresh(self):
        self.on_sort(self.sort_key)

    def fill(self, doc_rows, note):
        rows, tags = document_table_rows(doc_rows)
        self.table.set_rows(rows, tags)
        self.info_label.configure(text=note)

    def on_sort_title(self):
        self.on_sort("title")

    def on_sort_level(self):
        self.on_sort("level")

    def on_sort(self, key):
        self.sort_key = key
        response = self.call("DOCS", key)
        if response is None:
            return
        word = "title (A to Z)"
        if key == "level":
            word = "security level (Top Secret first)"
        self.fill(response.rows, str(len(response.rows)) + " documents, sorted by " + word + " with merge sort")

    def on_search_id(self):
        doc_id = self.id_entry.get()
        if doc_id == "":
            dialogs.show_message(self, "Search by ID", "Type a document ID, e.g. D07.", "info")
            return
        response = self.call("DOC_GET", doc_id)
        if response is None:
            return
        if not response.ok:
            dialogs.show_message(self, "Search by ID", response.message, "info")
            return
        self.fill(response.rows, "Found by searching the binary search tree")
        self.table.select_first()

    def on_search_title(self):
        text = self.title_entry.get()
        if text == "":
            self.refresh()
            return
        response = self.call("DOC_SEARCH_TITLE", text)
        if response is None:
            return
        self.fill(response.rows, str(len(response.rows)) + " title(s) starting with \"" + text +
                  "\" (binary search)")

    def on_add_click(self):
        self.on_add()

    def on_add(self):
        dialog = AddDocumentDialog(self)
        dialog.show()
        return dialog

    def on_delete(self):
        selected = self.table.selected_values()
        if selected is None:
            dialogs.show_message(self, "Delete Document", "Select a document in the table first.", "info")
            return
        if not dialogs.ask_yes_no(self, "Delete Document",
                                  "Delete " + selected[0] + " (" + selected[1] + ")?\n\n"
                                  "It is removed from the BST (including the two-child case) "
                                  "and from the title array."):
            return
        response = self.call("DELETE_DOC", selected[0])
        if response is None:
            return
        if not response.ok:
            dialogs.show_message(self, "Delete Document", response.message, "error")
            return
        self.message(response.message)
        self.refresh()


class AddDocumentDialog(dialogs.RetroDialog):

    def __init__(self, screen):
        dialogs.RetroDialog.__init__(self, screen, "Add Document", "doc")
        self.screen = screen

        form = self.body
        self.id_entry = self.add_row(form, 0, "ID:", widgets.RetroEntry(form, 10))
        self.title_entry = self.add_row(form, 1, "Title:", widgets.RetroEntry(form, 30))
        self.owner_combo = self.add_row(form, 2, "Owner:", widgets.RetroCombo(form, [], 28))
        self.level_picker = self.add_row(form, 3, "Level:", widgets.LevelPicker(form))

        response = screen.call("NEXT_DOC_ID")
        if response is not None:
            self.id_entry.set(response.message)
        response = screen.call("DIRECTORY")
        if response is not None:
            choices = []
            for user in response.rows:
                choices.append(util.make_choice(user[0], user[1]))
            self.owner_combo.set_values(choices)

        self.add_button("Cancel", self.close)
        self.add_button("Add", self.on_add_click, default=True)
        self.first_focus = self.title_entry

    def add_row(self, form, row, label, widget):
        tk.Label(form, text=label, bg=theme.FACE, fg=theme.TEXT, font=theme.FONT_BODY, width=8,
                 anchor="w").grid(row=row, column=0, sticky="w", pady=5)
        widget.grid(row=row, column=1, sticky="w", pady=5)
        return widget

    def on_add_click(self):
        self.submit()

    def submit(self):
        """Sends the new document to the C++ DocumentManager. Returns True on success."""
        if self.owner_combo.get() == "":
            dialogs.show_message(self, "Add Document", "Choose the owner.", "warning")
            return False
        if self.level_picker.get() < 0:
            dialogs.show_message(self, "Add Document", "Choose a security level.", "warning")
            return False
        response = self.screen.call("ADD_DOC", self.id_entry.get(), self.title_entry.get(),
                                    util.id_from_choice(self.owner_combo.get()), self.level_picker.get())
        if response is None:
            self.close()
            return False
        if not response.ok:
            dialogs.show_message(self, "Add Document", response.message, "error")
            return False
        self.close()
        self.screen.refresh()
        self.screen.message(response.message)
        return True
