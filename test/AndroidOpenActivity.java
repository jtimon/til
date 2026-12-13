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
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.function.BiConsumer;
import til.android_open.AndroidOpen;

/** Device-only #507 fixture. The resolver reads a grant, not a filesystem path. */
public final class AndroidOpenActivity extends Activity {
    private static final String AUTHORITY = "org.til.openprobe.documents";
    private Button open, save;
    private EditText body;
    private TextView name, status, dirty;
    private boolean rendering;

    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        open = new Button(this); open.setAllCaps(false); open.setText("Open file"); layout.addView(open);
        save = new Button(this); save.setAllCaps(false); save.setText("Save a copy"); layout.addView(save);
        name = new TextView(this); layout.addView(name);
        body = new EditText(this); body.setContentDescription("Document text"); layout.addView(body);
        dirty = new TextView(this); layout.addView(dirty);
        status = new TextView(this); layout.addView(status);
        // Only the delayed provider exposes this control, once openDocument
        // is waiting on the worker thread. Typing remains a normal UI event.
        Button resume = new Button(this); resume.setAllCaps(false);
        resume.setVisibility(Button.GONE); layout.addView(resume);
        Source.paused = (operation,gate) -> runOnUiThread(() -> {
            resume.setText("Resume " + operation);
            resume.setOnClickListener(v -> { resume.setVisibility(Button.GONE); gate.countDown(); });
            resume.setVisibility(Button.VISIBLE);
        });
        setContentView(layout); render();
        body.addTextChangedListener(new TextWatcher() {
            public void beforeTextChanged(CharSequence s,int start,int count,int after) {}
            public void onTextChanged(CharSequence s,int start,int before,int count) {}
            public void afterTextChanged(Editable s) { if (!rendering) { AndroidOpen.edited(s.toString()); render(); } }
        });
        open.setOnClickListener(v -> {
            AndroidOpen.begin_open();
            startActivityForResult(new Intent(Intent.ACTION_OPEN_DOCUMENT)
                .addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain")
                .putExtra(DocumentsContract.EXTRA_INITIAL_URI, DocumentsContract.buildDocumentUri(AUTHORITY,"root")), 1);
        });
        save.setOnClickListener(v -> startActivityForResult(new Intent(Intent.ACTION_CREATE_DOCUMENT)
            .addCategory(Intent.CATEGORY_OPENABLE).setType("text/plain")
            .putExtra(Intent.EXTRA_TITLE,AndroidOpen.document_name())
            .putExtra(DocumentsContract.EXTRA_INITIAL_URI,getIntent().getData()), 2));
    }

    @Override protected void onDestroy() {
        Source.paused = null;
        super.onDestroy();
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
        if (request == 2) {
            if (result == RESULT_CANCELED) { status.setText("Copy cancelled"); return; }
            Uri destination = data == null ? null : data.getData();
            if (result != RESULT_OK || destination == null) { status.setText("Copy failed: No document URI"); return; }
            byte[] contents = AndroidOpen.document_text().getBytes(StandardCharsets.UTF_8);
            open.setEnabled(false); save.setEnabled(false);
            new Thread(() -> {
                String outcome;
                try (OutputStream out = getContentResolver().openOutputStream(destination,"wt")) {
                    if (out == null) throw new IOException("Provider unavailable");
                    out.write(contents);
                    outcome = "Copy saved";
                } catch (IOException | SecurityException e) { outcome = "Copy failed: " + e; }
                final String message = outcome;
                runOnUiThread(() -> { render(); status.setText(message); open.setEnabled(true); save.setEnabled(true); });
            }).start();
            return;
        }
        if (request != 1) return;
        if (result == RESULT_CANCELED) { AndroidOpen.cancelled(); render(); return; }
        Uri uri = data == null ? null : data.getData();
        if (result != RESULT_OK || uri == null) { AndroidOpen.failed("No document URI"); render(); return; }
        open.setEnabled(false); save.setEnabled(false);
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
                runOnUiThread(() -> { AndroidOpen.opened(label,contents); render(); open.setEnabled(true); save.setEnabled(true); });
            } catch (IOException | SecurityException e) {
                runOnUiThread(() -> { AndroidOpen.failed(e.toString()); render(); open.setEnabled(true); save.setEnabled(true); });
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
        private static volatile BiConsumer<String,CountDownLatch> paused;
        private static final class Destination {
            final String root, title, child;
            volatile String name;
            Destination(String root,String title,String child) { this.root = root; this.title = title; this.child = child; }
            boolean contains(String id) { return root.equals(id) || (child.equals(id) && name != null); }
        }
        private final Destination delayed = new Destination("slow","Delayed destination","D");
        private final Destination[] destinations = {new Destination("sink","Refusing destination","C"), delayed};
        @Override public boolean onCreate() { return true; }
        @Override public Cursor queryRoots(String[] projection) {
            MatrixCursor c = new MatrixCursor(projection == null ? ROOT : projection);
            MatrixCursor.RowBuilder r = c.newRow();
            r.add(ROOT[0],"root").add(ROOT[1],"root").add(ROOT[2],"Til test documents")
                .add(ROOT[3],Root.FLAG_LOCAL_ONLY).add(ROOT[4],"text/plain").add(ROOT[5],android.R.drawable.ic_menu_agenda);
            for (Destination d : destinations) c.newRow().add(ROOT[0],d.root).add(ROOT[1],d.root).add(ROOT[2],d.title)
                .add(ROOT[3],Root.FLAG_LOCAL_ONLY | Root.FLAG_SUPPORTS_CREATE).add(ROOT[4],"text/plain").add(ROOT[5],android.R.drawable.ic_menu_agenda);
            return c;
        }
        private void row(MatrixCursor c,String id) throws FileNotFoundException {
            for (Destination d : destinations) if (d.contains(id)) {
                boolean dir = id.equals(d.root);
                c.newRow().add(DOC[0],id).add(DOC[1],dir ? d.title : d.name)
                    .add(DOC[2],dir ? Document.MIME_TYPE_DIR : "text/plain")
                    .add(DOC[3],dir ? Document.FLAG_DIR_SUPPORTS_CREATE : Document.FLAG_SUPPORTS_WRITE).add(DOC[4],dir ? null : 0);
                return;
            }
            boolean root = id.equals("root");
            c.newRow().add(DOC[0],id).add(DOC[1],sourceName(id))
                .add(DOC[2],root ? Document.MIME_TYPE_DIR : "text/plain").add(DOC[3],0).add(DOC[4],root ? null : 3);
        }
        private String sourceName(String id) throws FileNotFoundException {
            switch (id) {
                case "root": return "Til test documents";
                case "A": return "note.txt";
                case "B": return "unavailable.txt";
                case "E": return "slow.txt";
                default: throw new FileNotFoundException(id);
            }
        }
        @Override public Cursor queryDocument(String id,String[] projection) throws FileNotFoundException {
            MatrixCursor c = new MatrixCursor(projection == null ? DOC : projection); row(c,id); return c;
        }
        @Override public Cursor queryChildDocuments(String parent,String[] projection,String sort) throws FileNotFoundException {
            MatrixCursor c = new MatrixCursor(projection == null ? DOC : projection);
            for (Destination d : destinations) if (parent.equals(d.root)) {
                if (d.name != null) row(c,d.child);
                return c;
            }
            if (!parent.equals("root")) throw new FileNotFoundException(parent);
            row(c,"A"); row(c,"B"); row(c,"E"); return c;
        }
        @Override public String createDocument(String parent,String mime,String name) throws FileNotFoundException {
            for (Destination d : destinations) if (parent.equals(d.root) && mime.equals("text/plain") && d.name == null) {
                d.name = name;
                return d.child;
            }
            throw new FileNotFoundException(name);
        }
        @Override public DocumentsContract.Path findDocumentPath(String parent, String child) throws FileNotFoundException {
            String root = "root";
            for (Destination d : destinations) if (d.contains(child)) root = d.root;
            if (parent != null && !parent.equals(root)) throw new FileNotFoundException(parent);
            if (root.equals("root")) sourceName(child);
            return new DocumentsContract.Path(parent == null ? root : null, child.equals(root)
                ? java.util.Collections.singletonList(root) : java.util.Arrays.asList(root,child));
        }
        private void pause(String operation) throws FileNotFoundException {
            CountDownLatch gate = new CountDownLatch(1);
            paused.accept(operation,gate);
            try {
                if (!gate.await(60,TimeUnit.SECONDS)) throw new FileNotFoundException(operation + " never resumed");
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
                throw new FileNotFoundException(operation + " interrupted");
            }
        }
        @Override public ParcelFileDescriptor openDocument(String id,String mode,CancellationSignal signal) throws FileNotFoundException {
            for (Destination d : destinations) if (d.child.equals(id) && d.name != null && mode.contains("w")) {
                if (d != delayed) throw new FileNotFoundException("output stream refused");
                pause("write");
                File copy = new File(getContext().getExternalFilesDir(null),"delayed-copy");
                return ParcelFileDescriptor.open(copy,ParcelFileDescriptor.parseMode(mode));
            }
            if (!"r".equals(mode)) throw new FileNotFoundException("document unavailable");
            if ("E".equals(id)) pause("read");
            else if (!"A".equals(id)) throw new FileNotFoundException("document unavailable");
            File source = new File(getContext().getFilesDir(),"probe-bytes");
            try { if (source.createNewFile()) try (OutputStream out = new FileOutputStream(source)) {
                out.write("T\u00e9".getBytes(StandardCharsets.UTF_8));
            } }
            catch (IOException e) { throw new FileNotFoundException(e.toString()); }
            return ParcelFileDescriptor.open(source,ParcelFileDescriptor.MODE_READ_ONLY);
        }
    }
}
