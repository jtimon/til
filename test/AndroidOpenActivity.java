package org.til.openprobe;

import android.app.Activity;
import android.content.ContentResolver;
import android.content.Intent;
import android.database.Cursor;
import android.database.MatrixCursor;
import android.net.Uri;
import android.os.Bundle;
import android.os.CancellationSignal;
import android.os.ParcelFileDescriptor;
import android.provider.DocumentsContract;
import android.provider.DocumentsContract.Document;
import android.provider.DocumentsContract.Root;
import android.provider.DocumentsProvider;
import android.provider.OpenableColumns;
import android.text.Editable;
import android.text.TextWatcher;
import android.widget.*;
import java.io.*;
import java.nio.charset.StandardCharsets;
import til.android_open.AndroidOpen;

/** Device-only #507 fixture. The resolver reads a grant, not a filesystem path. */
public final class AndroidOpenActivity extends Activity {
    private static final String AUTHORITY = "org.til.openprobe.documents";
    private Button open;
    private EditText body;
    private TextView name, status, dirty;
    private boolean rendering;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        open = new Button(this); open.setAllCaps(false); open.setText("Open file"); layout.addView(open);
        name = new TextView(this); layout.addView(name);
        body = new EditText(this); body.setContentDescription("Document text"); layout.addView(body);
        dirty = new TextView(this); layout.addView(dirty);
        status = new TextView(this); layout.addView(status);
        setContentView(layout); render();
        body.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence s,int start,int count,int after) {}
            public void onTextChanged(CharSequence s,int start,int before,int count) {}
            public void afterTextChanged(Editable s) { if (!rendering) { AndroidOpen.edited(s.toString()); render(); } }
        });
        open.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT)
            .addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain")
            .putExtra(DocumentsContract.EXTRA_INITIAL_URI, DocumentsContract.buildDocumentUri(AUTHORITY,"root")), 1));
    }

    private void render() {
        rendering = true;
        name.setText(AndroidOpen.document_name());
        String text = AndroidOpen.document_text();
        if (!text.contentEquals(body.getText())) body.setText(text);
        dirty.setText(AndroidOpen.document_dirty() ? "Unsaved" : "Clean");
        status.setText(AndroidOpen.document_status());
        rendering = false;
    }

    @Override protected void onActivityResult(int request,int result,Intent data) {
        super.onActivityResult(request,result,data);
        if (request != 1) return;
        if (result == RESULT_CANCELED) { AndroidOpen.cancelled(); render(); return; }
        Uri uri = data == null ? null : data.getData();
        if (result != RESULT_OK || uri == null) { AndroidOpen.failed("No document URI"); render(); return; }
        open.setEnabled(false);
        new Thread(() -> {
            ContentResolver resolver = getContentResolver();
            try {
                final String label;
                try (Cursor c = resolver.query(uri,new String[]{OpenableColumns.DISPLAY_NAME},null,null,null)) {
                    if (c == null || !c.moveToFirst() || c.isNull(0)) throw new IOException("No display name");
                    label = c.getString(0);
                }
                byte[] contents;
                try (InputStream in = resolver.openInputStream(uri)) {
                    if (in == null) throw new IOException("Provider unavailable");
                    ByteArrayOutputStream out = new ByteArrayOutputStream(); byte[] buf = new byte[8192];
                    for (int n; (n=in.read(buf)) != -1;) out.write(buf,0,n);
                    contents = out.toByteArray();
                }
                runOnUiThread(() -> { AndroidOpen.opened(label,contents); render(); open.setEnabled(true); });
            } catch (IOException | SecurityException e) {
                runOnUiThread(() -> { AndroidOpen.failed(e.toString()); render(); open.setEnabled(true); });
            }
        }).start();
    }

    /** A real SAF source with opaque IDs and a deterministic open failure.
     * The editor adapter above does not need to know this provider's IDs. */
    public static final class Source extends DocumentsProvider {
        private static final String[] ROOT = {Root.COLUMN_ROOT_ID, Root.COLUMN_DOCUMENT_ID, Root.COLUMN_TITLE,
            Root.COLUMN_FLAGS, Root.COLUMN_MIME_TYPES, Root.COLUMN_ICON};
        private static final String[] DOC = {Document.COLUMN_DOCUMENT_ID, Document.COLUMN_DISPLAY_NAME,
            Document.COLUMN_MIME_TYPE, Document.COLUMN_FLAGS, Document.COLUMN_SIZE};
        @Override public boolean onCreate() { return true; }
        @Override public Cursor queryRoots(String[] projection) {
            MatrixCursor c = new MatrixCursor(projection == null ? ROOT : projection);
            MatrixCursor.RowBuilder r = c.newRow();
            r.add(ROOT[0],"root").add(ROOT[1],"root").add(ROOT[2],"Til test documents")
                .add(ROOT[3],Root.FLAG_LOCAL_ONLY).add(ROOT[4],"text/plain").add(ROOT[5],android.R.drawable.ic_menu_agenda);
            return c;
        }
        private void row(MatrixCursor c,String id) throws FileNotFoundException {
            if (!id.equals("root") && !id.equals("A") && !id.equals("B")) throw new FileNotFoundException(id);
            boolean root = id.equals("root");
            c.newRow().add(DOC[0],id).add(DOC[1],root ? "Til test documents" : id.equals("A") ? "note.txt" : "unavailable.txt")
                .add(DOC[2],root ? Document.MIME_TYPE_DIR : "text/plain").add(DOC[3],0).add(DOC[4],root ? null : 3);
        }
        @Override public Cursor queryDocument(String id,String[] projection) throws FileNotFoundException {
            MatrixCursor c = new MatrixCursor(projection == null ? DOC : projection); row(c,id); return c;
        }
        @Override public Cursor queryChildDocuments(String parent,String[] projection,String sort) throws FileNotFoundException {
            if (!parent.equals("root")) throw new FileNotFoundException(parent);
            MatrixCursor c = new MatrixCursor(projection == null ? DOC : projection); row(c,"A"); row(c,"B"); return c;
        }
        @Override public DocumentsContract.Path findDocumentPath(String parent, String child) throws FileNotFoundException {
            if (parent != null && !parent.equals("root")) throw new FileNotFoundException(parent);
            if (!child.equals("root") && !child.equals("A") && !child.equals("B")) throw new FileNotFoundException(child);
            return new DocumentsContract.Path(parent == null ? "root" : null, child.equals("root")
                ? java.util.Collections.singletonList("root") : java.util.Arrays.asList("root",child));
        }
        @Override public ParcelFileDescriptor openDocument(String id,String mode,CancellationSignal signal) throws FileNotFoundException {
            if (!"A".equals(id) || !"r".equals(mode)) throw new FileNotFoundException("document unavailable");
            File source = new File(getContext().getFilesDir(),"probe-bytes");
            try (OutputStream out = new FileOutputStream(source)) { out.write("T\u00e9".getBytes(StandardCharsets.UTF_8)); }
            catch (IOException e) { throw new FileNotFoundException(e.toString()); }
            return ParcelFileDescriptor.open(source,ParcelFileDescriptor.MODE_READ_ONLY);
        }
    }
}
