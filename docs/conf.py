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


# --------------------------------
# Generated "other symbols" page
# --------------------------------
#
# Collects every symbol that carries a Doxygen comment but is not placed
# by a doxygen* directive on any hand written page, and emits them into
# generated/symbols.md, grouped by the file that declares them.

_SYMBOLS_PAGE = "generated/symbols.md"

# Source paths (fnmatch patterns, relative to the repository root) whose
# symbols are never listed, e.g. vendored third party code.
_SYMBOLS_EXCLUDE = [
    "sys/lib/crypto/monocypher.c",
    "sys/sys/crypto/monocypher.h",
]

_DIRECTIVE_FOR_KIND = {
    "define": "doxygendefine",
    "function": "doxygenfunction",
    "typedef": "doxygentypedef",
    "variable": "doxygenvariable",
    "enum": "doxygenenum",
    "struct": "doxygenstruct",
    "union": "doxygenunion",
}

_PLACED_DIRECTIVE = re.compile(
    r"^[ \t]*(?:```|:::)\{(doxygen\w+)\}[ \t]*([^\s(]+)", re.MULTILINE
)


def _has_doc(elem):
    return any(
        "".join(sub.itertext()).strip()
        for sub in (elem.find("briefdescription"), elem.find("detaileddescription"))
        if sub is not None
    )


def _is_internal(elem):
    """True if the symbol's documentation is marked @internal.

    Requires INTERNAL_DOCS = YES in the Doxyfile; otherwise Doxygen drops
    the comment and the symbol looks undocumented. Doxygen hoists the
    @brief out and wraps the rest in <internal>, so a symbol is internal
    when its detailed description has nothing outside <internal>. A public
    description followed by @internal notes stays public.
    """
    detail = elem.find("detaileddescription")
    if detail is None or detail.find(".//internal") is None:
        return False

    def public_text(node):
        if node.tag == "internal":
            return ""
        return (node.text or "") + "".join(
            public_text(c) + (c.tail or "") for c in node
        )

    return not public_text(detail).strip()


def _documented_symbols(xml_dir):
    """Yield (file, kind, name, internal) for every Doxygen-annotated symbol."""
    import xml.etree.ElementTree as ET

    index = ET.parse(os.path.join(xml_dir, "index.xml")).getroot()
    for compound in index.findall("compound"):
        if compound.get("kind") != "file":
            continue
        refid = compound.get("refid")
        assert refid is not None
        cdef = ET.parse(os.path.join(xml_dir, refid + ".xml")).find("compounddef")
        assert cdef is not None
        location = cdef.find("location")
        assert location is not None
        path = location.get("file")
        assert path is not None
        for member in cdef.iter("memberdef"):
            if _has_doc(member):
                kind = member.get("kind")
                name = member.findtext("name")
                assert kind is not None and name is not None
                yield path, kind, name, _is_internal(member)
        for inner in cdef.findall("innerclass"):
            inner_refid = inner.get("refid")
            assert inner_refid is not None
            idef = ET.parse(os.path.join(xml_dir, inner_refid + ".xml")).find(
                "compounddef"
            )
            assert idef is not None
            if _has_doc(idef):
                kind = idef.get("kind")
                name = idef.findtext("compoundname")
                assert kind is not None and name is not None
                yield path, kind, name, _is_internal(idef)


def _placed_symbols(srcdir):
    """Return (names, files) already placed by doxygen* directives."""
    from pathlib import Path

    names, files = set(), set()
    for page in Path(srcdir).rglob("*.md"):
        if page.relative_to(srcdir).as_posix() == _SYMBOLS_PAGE:
            continue
        for directive, arg in _PLACED_DIRECTIVE.findall(page.read_text()):
            (files if directive == "doxygenfile" else names).add(arg)
    return names, files


def _generate_symbols_page(app):
    from fnmatch import fnmatch

    xml_dir = os.path.abspath(os.path.join(app.srcdir, breathe_projects["nyx"]))
    out = os.path.join(app.srcdir, _SYMBOLS_PAGE)
    lines = ["# Other symbols", ""]

    if not os.path.isfile(os.path.join(xml_dir, "index.xml")):
        lines.append(f"Doxygen XML not found at `{xml_dir}`; run `make docs`.")
    else:
        placed_names, placed_files = _placed_symbols(app.srcdir)
        # {internal: {file: [(kind, name)]}}
        sections, seen = {False: {}, True: {}}, set()
        # Headers first, so a symbol declared in a header and documented
        # again at its definition is listed under the header.
        for path, kind, name, internal in sorted(
            _documented_symbols(xml_dir), key=lambda s: (not s[0].endswith(".h"), s[0])
        ):
            if (
                kind not in _DIRECTIVE_FOR_KIND
                or name in placed_names
                or (kind, name) in seen
                or any(path.endswith(f) for f in placed_files)
                or any(fnmatch(path, p) for p in _SYMBOLS_EXCLUDE)
            ):
                continue
            seen.add((kind, name))
            sections[internal].setdefault(path, []).append((kind, name))

        if not seen:
            lines.append(
                "Every documented symbol is covered elsewhere in this documentation."
            )
        else:
            lines += ["Documented symbols that are not covered by any other page.", ""]
        for internal, title in ((False, "Public symbols"), (True, "Internal symbols")):
            by_file = sections[internal]
            if not by_file:
                continue
            lines += [f"## {title}", ""]
            if internal:
                lines += [
                    (
                        "Symbols marked `@internal`. These are implementation details "
                        "and should not be used outside the code that defines them."
                    ),
                    "",
                ]
            for path in sorted(by_file):
                lines += [f"### `{path}`", ""]
                for kind, name in by_file[path]:
                    lines += [
                        f"```{{{_DIRECTIVE_FOR_KIND[kind]}}} {name}",
                        ":project: nyx",
                        "```",
                        "",
                    ]

    text = "\n".join(lines).rstrip() + "\n"
    os.makedirs(os.path.dirname(out), exist_ok=True)
    # Only rewrite on change, so Sphinx does not rebuild the page needlessly.
    if not os.path.exists(out) or open(out).read() != text:
        with open(out, "w") as f:
            f.write(text)


def _render_internal_docs():
    """Make Breathe render @internal documentation.

    Breathe parses Doxygen's <internal> elements (emitted with
    INTERNAL_DOCS = YES) but has no visitor for them, so their contents
    are silently dropped. Render them as their plain children.
    """
    from breathe.renderer.sphinxrenderer import SphinxRenderer

    def visit_docinternal(self, node):
        return self.render_iterable(node.content_)

    for node_type in (
        "docinternal",
        "docinternals1",
        "docinternals2",
        "docinternals3",
        "docinternals4",
    ):
        SphinxRenderer.methods.setdefault(node_type, visit_docinternal)


def setup(app):
    _render_internal_docs()
    app.connect("builder-inited", _generate_symbols_page)
    app.connect("source-read", _convert_admonitions)
