package org.ps2port.tekken5;
import android.app.Activity;
import android.os.Bundle;
import android.content.Intent;
import android.net.Uri;
import android.provider.DocumentsContract;
import android.database.Cursor;
import android.widget.Button;
import android.widget.LinearLayout;
import android.widget.TextView;
import java.util.ArrayList;
public class MainActivity extends Activity {
 private static final int PICK_FOLDER=42; private TextView status;
 static { System.loadLibrary("portcore"); }
 private native String nativeInspect(String[] names);
 @Override public void onCreate(Bundle saved) {
  super.onCreate(saved);
  LinearLayout layout=new LinearLayout(this); layout.setOrientation(LinearLayout.VERTICAL); layout.setPadding(28,36,28,28);
  TextView title=new TextView(this); title.setText("PS2 Native Port Research\nTekken 5 • Android ARMv7"); title.setTextSize(22); layout.addView(title);
  status=new TextView(this); status.setText("\nSelect your game-file folder (e.g. Internal storage/ps_2_port/Tekken5).\n\nPrototype: inventories files only; it does not run or translate the game yet."); status.setTextSize(16); layout.addView(status);
  Button choose=new Button(this); choose.setText("Select game folder"); layout.addView(choose);
  choose.setOnClickListener(v->{ Intent i=new Intent(Intent.ACTION_OPEN_DOCUMENT_TREE); i.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION|Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION); startActivityForResult(i,PICK_FOLDER); });
  setContentView(layout);
 }
 @Override protected void onActivityResult(int requestCode,int resultCode,Intent data) {
  super.onActivityResult(requestCode,resultCode,data);
  if(requestCode!=PICK_FOLDER||resultCode!=RESULT_OK||data==null||data.getData()==null)return;
  Uri tree=data.getData(); try { getContentResolver().takePersistableUriPermission(tree,Intent.FLAG_GRANT_READ_URI_PERMISSION); }catch(Exception ignored){}
  ArrayList<String> names=new ArrayList<>();
  Uri children=DocumentsContract.buildChildDocumentsUriUsingTree(tree,DocumentsContract.getTreeDocumentId(tree));
  Cursor c=getContentResolver().query(children,new String[]{DocumentsContract.Document.COLUMN_DISPLAY_NAME,DocumentsContract.Document.COLUMN_MIME_TYPE},null,null,null);
  if(c!=null){while(c.moveToNext())names.add(c.getString(0)+(DocumentsContract.Document.MIME_TYPE_DIR.equals(c.getString(1))?"/":""));c.close();}
  status.setText("Folder selected. Top-level entries: "+names.size()+"\n\n"+nativeInspect(names.toArray(new String[0])));
 }
}