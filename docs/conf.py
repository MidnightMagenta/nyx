import os
import re

project = "NyxOS"
author = "MidnightMagenta"
copyright = "MidnightMagenta"

extensions = [
    "breathe",
    "myst_parser",
]

source_suffix = {".md": "markdown"}
root_doc = "index"
exclude_patterns = ["Doxyfile"]

# --------------------------------
# MyST (Markdown)
# --------------------------------

myst_enable_extensions = [
    "colon_fence",
    "deflist",
]
myst_heading_anchors = 4

# --------------------------------
# Breathe (Doxygen XML)
# --------------------------------

breathe_projects = {
    "nyx": os.environ.get("NYX_DOXYGEN_XML", "../build/docs/doxygen/xml")
}
breathe_default_project = "nyx"
breathe_domain_by_extension = {"h": "c", "c": "c", "S": "c"}
breathe_default_members = ("members", "undoc-members")

# Attribute macros from sys/sys/compiler.h, so the C/C++ declaration parsers
# accept declarations that use them.
_ATTR_MACROS = ["__packed", "__noreturn", "__visible", "__unused", "__weak"]
_ATTR_PARAM_MACROS = ["__align", "__section", "__weak_alias"]
c_id_attributes = cpp_id_attributes = _ATTR_MACROS
c_paren_attributes = cpp_paren_attributes = _ATTR_PARAM_MACROS

# --------------------------------
# HTML output
# --------------------------------

html_theme = "sphinx_rtd_theme"
html_title = "NyxOS documentation"
html_show_sourcelink = False
html_theme_options = {
    "navigation_depth": 3,
    "collapse_navigation": False,
    "titles_only": False,
    "style_external_links": True,
}

# --------------------------------
# GitHub style admonitions
# --------------------------------
#
# The docs use GitHub's "> [!NOTE]" syntax so they also render nicely on
# GitHub. MyST does not understand it, so rewrite such blockquotes into
# MyST admonition fences before parsing.

_GH_ADMONITION = re.compile(
    r"^(?P<indent>[ \t]*)>[ \t]*\[!(?P<kind>note|tip|important|warning|caution)\][ \t]*\n"
    r"(?P<body>(?:(?P=indent)>.*(?:\n|$))*)",
    re.IGNORECASE | re.MULTILINE,
)


def _gh_admonition(match):
    indent = match.group("indent")
    kind = match.group("kind").lower()
    body = [
        re.sub(r"^[ \t]*>[ \t]?", "", line) for line in match.group("body").splitlines()
    ]
    return (
        f"{indent}```{{{kind}}}\n"
        + "".join(f"{indent}{line}\n" for line in body)
        + f"{indent}```\n"
    )


def _convert_admonitions(app, docname, source):
    source[0] = _GH_ADMONITION.sub(_gh_admonition, source[0])


def setup(app):
    app.connect("source-read", _convert_admonitions)
