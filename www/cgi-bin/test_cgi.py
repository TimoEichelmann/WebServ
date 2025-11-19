#!/usr/bin/env python3

import cgi
import os

print("Content-Type: text/html\r\n\r\n")

# Handle query string (GET)
import os
query_string = os.environ.get("QUERY_STRING", "")
print(f"<p>Query string: {query_string}</p>")

# Handle file upload (POST with multipart/form-data)
form = cgi.FieldStorage()

if "file2" in form:
    file_item = form["file2"]
    if file_item.filename:
        # Save file to disk
        upload_dir = "/tmp/uploads"
        os.makedirs(upload_dir, exist_ok=True)
        filepath = os.path.join(upload_dir, os.path.basename(file_item.filename))

        with open(filepath, 'wb') as f:
            f.write(file_item.file.read())

        print(f"<p>File '{file_item.filename}' uploaded successfully!</p>")
    else:
        print("<p>No file was uploaded.</p>")
else:
    print("<p>No file field in the form.</p>")
#print("Content-Type: text/plain\r\n\r\nHi from CGI")