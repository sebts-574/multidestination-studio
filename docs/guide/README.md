# Documentation (PDF)

`build_docs.py` builds the PDF documents with ReportLab, in English, French and Norwegian:

```sh
python3 build_docs.py ..              # every document, written to docs/
python3 build_docs.py .. quick_guide  # one document, in every language
```

| Document | Texts |
|---|---|
| User Guide / Guide utilisateur / Brukerveiledning | `content/user_guide_{en,fr,nb}.py` |
| Quick Guide / Guide rapide / Hurtigguide | `content/quick_guide_{en,fr,nb}.py` |
| Tutorial / Tutoriel / Veiledning | `content/tutorial_{en,fr,nb}.py` |

The layout (cover, pages, tables, screenshots) is shared, in `guide_kit.py`. The three languages of a document
keep the same structure: change them together. The French and Norwegian texts use the labels of the plugin
interface in that language (`data/locale/*.ini`).

Screenshots go in `shots/` under the file names given in the `shot()` calls; missing ones are drawn as
placeholders showing the expected file name. The screenshots show the English interface.
