# Feature 4: view / copy / download a document after the access check
# (Admin and Security Officer; employees use My Documents).

import tkinter as tk

import dialogs
import theme
import widgets
from screens.base import Screen
from screens.documents import document_table_rows


class OpenDocumentScreen(Screen):
    key = "open_document"
    title = "Open Document"
    icon = "eye"
    caption = "Every attempt goes through the access check · refusals are logged as DENIED"

    def build(self):
        box = widgets.GroupBox(self, "Open a document")
        box.pack(fill="x", pady=(0, 8))
        row = tk.Frame(box.body, bg=theme.FACE)
        row.pack(fill="x")
        widgets.body_label(row, "Document ID:").pack(side="left")
        self.doc_entry = widgets.RetroEntry(row, 10)
        self.doc_entry.pack(side="left", padx=8)
        widgets.RetroButton(row, "View", self.on_view, icon="eye", default=True).pack(side="left")
        widgets.RetroButton(row, "Copy", self.on_copy, icon="copy").pack(side="left", padx=(6, 0))
        widgets.RetroButton(row, "Download", self.on_download, icon="download").pack(side="left", padx=(6, 0))
        self.result_label = widgets.body_label(box.body, "Pick a document below or type its ID.",
                                               theme.MUTED, bold=True)
        self.result_label.pack(fill="x", pady=(10, 0))

        self.table = widgets.RetroTable(self, [("id", "ID", 60), ("title", "Title", 260), ("owner", "Owner", 70),
                                               ("level", "Level", 120), ("status", "Status", 200)], height=8)
        self.table.pack(fill="both", expand=True)
        self.table.bind_select(self.on_pick)

    def refresh(self):
        response = self.call("DOCS", "title")
        if response is None:
            return
        rows, tags = document_table_rows(response.rows)
        self.table.set_rows(rows, tags)

    def on_pick(self):
        selected = self.table.selected_values()
        if selected is not None:
            self.doc_entry.set(selected[0])

    def on_view(self):
        self.on_action("VIEW")

    def on_copy(self):
        self.on_action("COPY")

    def on_download(self):
        self.on_action("DOWNLOAD")

    def on_action(self, action):
        doc_id = self.doc_entry.get()
        if doc_id == "":
            dialogs.show_message(self, "Open Document", "Type or pick a document ID first.", "info")
            return
        response = self.call("OPEN", doc_id, action)
        if response is None:
            return
        if response.ok:
            self.result_label.configure(text=response.message, fg=theme.GOOD)
            self.message(response.message)
        else:
            self.result_label.configure(text=response.message, fg=theme.BAD_TEXT)
            dialogs.show_message(self, "Access Denied", response.message, "error")
        self.shell.refresh_status()
