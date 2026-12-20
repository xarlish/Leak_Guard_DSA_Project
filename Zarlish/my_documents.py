# Feature 4: the employee's documents, and sharing them.
# A share to someone below the document's level (or to EXTERNAL) is NOT
# blocked: it is recorded as UNAUTHORIZED, which is what leak tracing follows.

import tkinter as tk

import dialogs
import theme
import util
import widgets
from screens.base import Screen

EXTERNAL_CHOICE = "EXTERNAL — outside the organization"


def my_doc_rows(doc_rows):
    rows = []
    tags = []
    for doc in doc_rows:
        rows.append([doc[0], doc[1], doc[2], util.level_name(doc[3])])
        tags.append("level" + str(util.level_number(doc[3])))
    return rows, tags


class MyDocumentsScreen(Screen):
    key = "my_documents"
    title = "My Documents"
    icon = "doc"
    caption = "Allowed documents: in-order walk of the document BST, filtered by clearance ≥ level"

    def build(self):
        self.active_table = None

        self.allowed_box = widgets.GroupBox(self, "Documents your clearance allows")
        self.allowed_box.pack(fill="both", expand=True)
        self.table = widgets.RetroTable(self.allowed_box.body, [("id", "ID", 60), ("title", "Title", 280),
                                                                ("owner", "Owner", 80), ("level", "Level", 130)],
                                        height=8)
        self.table.pack(fill="both", expand=True)
        self.table.bind_select(self.on_select_allowed)

        self.received_box = widgets.GroupBox(self, "Received from someone — you are NOT cleared for these")
        self.received_table = widgets.RetroTable(self.received_box.body,
                                                 [("id", "ID", 60), ("title", "Title", 280),
                                                  ("owner", "Owner", 80), ("level", "Level", 130)], height=2)
        self.received_table.pack(fill="both", expand=True)
        self.received_table.bind_select(self.on_select_received)

        buttons = tk.Frame(self, bg=theme.FACE)
        # The bottom sections are packed before the table, so they keep their space on short screens.
        buttons.pack(fill="x", side="bottom", pady=(8, 0), before=self.allowed_box)
        widgets.body_label(buttons, "With the selected document:", theme.MUTED).pack(side="left")
        widgets.RetroButton(buttons, "Share…", self.on_share_click, icon="share", default=True).pack(side="right")
        widgets.RetroButton(buttons, "Download", self.on_download, icon="download").pack(side="right", padx=(0, 6))
        widgets.RetroButton(buttons, "Copy", self.on_copy, icon="copy").pack(side="right", padx=(0, 6))
        widgets.RetroButton(buttons, "View", self.on_view, icon="eye").pack(side="right", padx=(0, 6))

        # Any document can be tried by its ID. The C++ access check decides;
        # a refused attempt is written to the log as DENIED (+5 risk).
        other = widgets.GroupBox(self, "Any other document — every attempt is checked and logged")
        other.pack(side="bottom", fill="x", pady=(8, 0), before=self.allowed_box)
        row = tk.Frame(other.body, bg=theme.FACE)
        row.pack(fill="x")
        widgets.body_label(row, "Document ID:").pack(side="left")
        self.other_entry = widgets.RetroEntry(row, 8)
        self.other_entry.pack(side="left", padx=6)
        widgets.RetroButton(row, "View", self.on_view_other, icon="eye").pack(side="left")
        widgets.RetroButton(row, "Copy", self.on_copy_other, icon="copy").pack(side="left", padx=(6, 0))
        widgets.RetroButton(row, "Download", self.on_download_other, icon="download").pack(side="left", padx=(6, 0))
        widgets.RetroButton(row, "Share…", self.on_share_other_click, icon="share").pack(side="left", padx=(6, 0))

    def refresh(self):
        self.allowed_box.set_title("Documents your clearance allows (" +
                                   util.level_name(self.shell.user["level"]) + ")")
        response = self.call("MY_DOCS")
        if response is None:
            return
        rows, tags = my_doc_rows(response.rows)
        self.table.set_rows(rows, tags)

        response = self.call("RECEIVED_DOCS")
        if response is None:
            return
        rows, tags = my_doc_rows(response.rows)
        self.received_table.set_rows(rows, tags)
        # The "received" section only appears when there is something in it.
        if len(rows) > 0:
            self.received_box.pack(side="bottom", fill="x", pady=(8, 0), before=self.allowed_box)
        else:
            self.received_box.pack_forget()

    def on_select_allowed(self):
        self.active_table = self.table

    def on_select_received(self):
        self.active_table = self.received_table

    def selected_doc(self):
        """The document selected in whichever table was clicked last."""
        tables = [self.active_table, self.table, self.received_table]
        for table in tables:
            if table is not None and table.selected_values() is not None:
                return table.selected_values()
        return None

    def on_view(self):
        self.on_open("VIEW")

    def on_copy(self):
        self.on_open("COPY")

    def on_download(self):
        self.on_open("DOWNLOAD")

    def on_open(self, action):
        selected = self.selected_doc()
        if selected is None:
            dialogs.show_message(self, "My Documents", "Select a document first.", "info")
            return
        self.open_document(selected[0], selected[0] + " — " + selected[1], action)

    def open_document(self, doc_id, window_title, action):
        response = self.call("OPEN", doc_id, action)
        if response is None:
            return
        if response.ok:
            self.message(response.message)
            dialogs.show_message(self, window_title, response.message, "info")
        else:
            self.message("Refused and logged: " + doc_id)
            dialogs.show_message(self, "Access Denied", response.message, "error")

    # ----- any other document, by ID -----
    def on_view_other(self):
        self.on_open_other("VIEW")

    def on_copy_other(self):
        self.on_open_other("COPY")

    def on_download_other(self):
        self.on_open_other("DOWNLOAD")

    def on_open_other(self, action):
        doc_id = self.other_entry.get()
        if doc_id == "":
            dialogs.show_message(self, "Open Document", "Type a document ID, e.g. D07.", "info")
            return
        self.open_document(doc_id, doc_id, action)

    def on_share_other_click(self):
        self.on_share_other()

    def on_share_other(self):
        doc_id = self.other_entry.get()
        if doc_id == "":
            dialogs.show_message(self, "Share", "Type a document ID, e.g. D07.", "info")
            return None
        dialog = ShareDialog(self, doc_id.upper(), "(typed ID)")
        dialog.show()
        return dialog

    def on_share_click(self):
        self.on_share()

    def on_share(self):
        selected = self.selected_doc()
        if selected is None:
            dialogs.show_message(self, "Share", "Select a document first.", "info")
            return None
        dialog = ShareDialog(self, selected[0], selected[1])
        dialog.show()
        return dialog


class ShareDialog(dialogs.RetroDialog):

    def __init__(self, screen, doc_id, doc_title):
        dialogs.RetroDialog.__init__(self, screen, "Share " + doc_id, "share")
        self.screen = screen
        self.doc_id = doc_id

        widgets.body_label(self.body, doc_id + " — " + doc_title, theme.ACCENT2, bold=True).pack(anchor="w")
        row = tk.Frame(self.body, bg=theme.FACE)
        row.pack(fill="x", pady=(10, 0))
        widgets.body_label(row, "Share with:").pack(side="left")
        self.receiver_combo = widgets.RetroCombo(row, [], 30)
        self.receiver_combo.pack(side="left", padx=(8, 0))
        widgets.body_label(self.body,
                           "If the receiver's clearance is below this document's level, or the "
                           "receiver is outside the organization, the share still happens but is "
                           "recorded as UNAUTHORIZED in the leak graph.",
                           theme.MUTED, wrap=380).pack(anchor="w", pady=(10, 0))

        response = screen.call("DIRECTORY")
        if response is not None:
            choices = []
            for user in response.rows:
                if user[0] != screen.shell.user["id"]:
                    choices.append(util.make_choice(user[0], user[1]))
            choices.append(EXTERNAL_CHOICE)
            self.receiver_combo.set_values(choices)

        self.add_button("Cancel", self.close)
        self.add_button("Share", self.on_share_click, default=True)
        self.first_focus = self.receiver_combo

    def on_share_click(self):
        self.submit()

    def submit(self):
        """Shares the document. Returns the bridge's Response, or None."""
        receiver = util.id_from_choice(self.receiver_combo.get())
        if receiver == "":
            dialogs.show_message(self, "Share", "Choose who to share with.", "info")
            return None
        if receiver == "EXTERNAL":
            if not dialogs.ask_yes_no(self, "Share Outside",
                                      "This sends " + self.doc_id + " OUTSIDE the organization.\n"
                                      "The document will be marked as LEAKED. Are you sure?"):
                return None

        response = self.screen.call("SHARE", self.doc_id, receiver)
        if response is None:
            self.close()
            return None
        if not response.ok:
            dialogs.show_message(self, "Share", response.message, "error")
            return response

        self.close()
        self.screen.message("Shared " + self.doc_id + " with " + receiver + ".")
        flags = response.rows[0]
        if flags[1] == "1":
            dialogs.show_message(self.screen, "Sent Outside the Organization",
                                 self.doc_id + " was sent to EXTERNAL.\n\nIt is now marked as LEAKED "
                                 "and an alert has been raised for the Security Officers.", "warning")
        elif flags[0] == "1":
            dialogs.show_message(self.screen, "Unauthorized Transfer",
                                 self.doc_id + " was shared with " + receiver + ", who is not cleared "
                                 "for it.\n\nThe transfer has been recorded as UNAUTHORIZED and added "
                                 "to the leak graph.", "warning")
        self.screen.refresh()
        return response
