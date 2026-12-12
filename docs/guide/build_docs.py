"""Builds the Multidestination Studio PDF documents in English, French and Norwegian.

    python3 build_docs.py ..            # all documents, written to docs/
    python3 build_docs.py .. user_guide  # one document, in every language

Texts: content/<document>_<language>.py (a content() function and a TITLE). Layout: guide_kit.py.
"""
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "content"))

import guide_kit as kit  # noqa: E402

# document: (file name part per language, table of contents)
DOCS = {
    "user_guide": ({"en": "User-Guide", "fr": "Guide-utilisateur", "nb": "Brukerveiledning"}, True),
    "quick_guide": ({"en": "Quick-Guide", "fr": "Guide-rapide", "nb": "Hurtigguide"}, False),
    "tutorial": ({"en": "Tutorial", "fr": "Tutoriel", "nb": "Veiledning"}, False),
    "companion_guide": ({"en": "Companion-Module-Guide", "fr": "", "nb": ""}, False),
}
LANGS = ("en", "fr", "nb")


def main():
    out_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "..")
    only = sys.argv[2:] or list(DOCS)
    shots = os.path.join(HERE, "shots")
    for doc in only:
        names, toc = DOCS[doc]
        for lang in LANGS:
            mod_name = f"{doc}_{lang}"
            if not os.path.exists(os.path.join(HERE, "content", mod_name + ".py")):
                print("skipped (no text yet):", mod_name)
                continue
            mod = importlib.import_module(mod_name)
            kit.setup(lang, mod.TITLE, shots)
            out = os.path.join(out_dir, f"Multidestination-Studio-{kit.VERSION}-{names[lang]}.pdf")
            n = kit.build_pdf(out, mod.content(), mod.TITLE, lang, toc=toc)
            print("written", os.path.relpath(out, out_dir), "screenshots:", n)


if __name__ == "__main__":
    main()
