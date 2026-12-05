#!/usr/bin/env python3
"""
Author: Leonardo de Sousa Marques
Affiliation: Embedded Computing Lab (ECL), Federal University of Santa Catarina (UFSC)

Description:
    Converts JSON Schema files (lfc_toolkit/docs/source/schema/) into
    Sphinx-compatible .rst files and integrates them as a second index.

Usage:
    python convert_schema_to_rst.py [--project-root PATH]

Options:
    --project-root PATH   Root of the project (default: current directory)
"""

import json
import re
import sys
from pathlib import Path


# RST helpers

def _rst_title(text: str, char: str) -> str:
    line = char * len(text)
    return f"{text}\n{line}\n"


def _rst_section(text: str, char: str) -> str:
    line = char * len(text)
    return f"\n{text}\n{line}\n"


def _code_block(value, language: str = "json") -> str:
    dumped = json.dumps(value, indent=4, ensure_ascii=False)
    lines = [f".. code-block:: {language}", ""]
    for line in dumped.splitlines():
        lines.append("   " + line)
    lines.append("")
    return "\n".join(lines)


# Schema traversal

def _resolve_ref(ref: str, root_schema: dict) -> dict:
    """Very simple local $ref resolver (handles #/definitions/...)."""
    if not ref.startswith("#/"):
        return {}
    parts = ref.lstrip("#/").split("/")
    node = root_schema
    for p in parts:
        node = node.get(p, {})
    return node


def _get_type_label(prop: dict, root_schema: dict) -> str:
    if "$ref" in prop:
        prop = {**_resolve_ref(prop["$ref"], root_schema), **prop}
    t = prop.get("type", "")
    if isinstance(t, list):
        return " or ".join(t)
    if t == "array":
        items = prop.get("items", {})
        item_type = items.get("type", "")
        if items.get("enum"):
            return f"array of enum (of {item_type})"
        return f"array of {item_type}" if item_type else "array"
    return t or "any"


def _required_label(prop_name: str, required_list: list) -> str:
    return "Yes" if prop_name in required_list else "No"


def _default_label(prop: dict) -> str | None:
    if "default" in prop:
        return json.dumps(prop["default"])
    return None


# RST generation for a single property

def _render_property(
    prop_name: str,
    prop: dict,
    root_schema: dict,
    required_list: list,
    depth: int,
    path: list[str],
    anchor_prefix: str,
) -> str:
    """Recursively render a single JSON Schema property as RST."""

    if "$ref" in prop:
        resolved = _resolve_ref(prop["$ref"], root_schema)
        prop = {**resolved, **prop}

    heading_chars = ["=", "-", "~", "^", "'", "`"]
    hchar = heading_chars[min(depth, len(heading_chars) - 1)]

    full_path = " > ".join(path + [prop_name])
    req = _required_label(prop_name, required_list)
    req_label = "[Required]" if req == "Yes" else "[Optional]"
    title = f"{req_label} ``{prop_name}``"

    anchor = anchor_prefix + prop_name.replace("-", "_").replace(".", "_")

    lines = [f".. _{anchor}:\n"]
    lines.append(_rst_section(title, hchar))
    lines.append(f"*Path:* ``{full_path}``\n")

    type_label = _get_type_label(prop, root_schema)
    default_val = _default_label(prop)
    defined_in = prop.get("$ref", "").replace("#/definitions/", "")

    info_rows = [("Type", f"``{type_label}``"), ("Required", req)]
    if default_val is not None:
        info_rows.append(("Default", f"``{default_val}``"))
    if defined_in:
        info_rows.append(("Defined in", f"``{defined_in}``"))

    lines.append(".. list-table::\n   :widths: 30 70\n   :header-rows: 0\n")
    for k, v in info_rows:
        lines.append(f"   * - **{k}**")
        lines.append(f"     - {v}")
    lines.append("")

    if "description" in prop:
        lines.append(prop["description"] + "\n")

    if "enum" in prop:
        lines.append("**Allowed values:**\n")
        for ev in prop["enum"]:
            lines.append(f"* ``{json.dumps(ev)}``")
        lines.append("")

    examples = prop.get("examples", [])
    if examples:
        lines.append("**Example(s):**\n")
        for ex in examples[:3]:
            lines.append(_code_block(ex))

    if prop.get("type") == "array":
        min_i = prop.get("minItems")
        max_i = prop.get("maxItems")
        if min_i is not None or max_i is not None:
            lines.append("**Array restrictions:**\n")
            if min_i is not None:
                lines.append(f"* Min items: ``{min_i}``")
            if max_i is not None:
                lines.append(f"* Max items: ``{max_i}``")
            lines.append("")

    if prop.get("type") == "object" and "properties" in prop:
        child_required = prop.get("required", [])
        for child_name, child_prop in prop["properties"].items():
            lines.append(
                _render_property(
                    child_name, child_prop, root_schema, child_required,
                    depth + 1, path + [prop_name], anchor + "_",
                )
            )

    # additionalProperties with $ref — render the referenced definition inline
    if prop.get("type") == "object" and "additionalProperties" in prop:
        add_props = prop["additionalProperties"]
        if "$ref" in add_props:
            resolved = _resolve_ref(add_props["$ref"], root_schema)
            if resolved.get("type") == "object" and "properties" in resolved:
                lines.append("Each entry in this object follows the structure below.\n")
                child_required = resolved.get("required", [])
                for child_name, child_prop in resolved["properties"].items():
                    lines.append(
                        _render_property(
                            child_name, child_prop, root_schema, child_required,
                            depth + 1, path + [prop_name], anchor + "_entry_",
                        )
                    )

    if prop.get("type") == "array":
        items_schema = prop.get("items", {})
        if "$ref" in items_schema:
            items_schema = {**_resolve_ref(items_schema["$ref"], root_schema), **items_schema}
        if items_schema.get("type") == "object" and "properties" in items_schema:
            lines.append(_rst_section(f"Items of ``{prop_name}``", hchar))
            child_required = items_schema.get("required", [])
            for child_name, child_prop in items_schema["properties"].items():
                lines.append(
                    _render_property(
                        child_name, child_prop, root_schema, child_required,
                        depth + 1, path + [prop_name, "items"], anchor + "_items_",
                    )
                )

    return "\n".join(lines)


# Full schema -> RST document

def schema_to_rst(schema: dict, schema_name: str) -> str:
    """Convert a full JSON Schema dict to a Sphinx RST document string."""

    title = schema.get("title", schema_name)
    description = schema.get("description", "")
    top_level_required = schema.get("required", [])
    properties = schema.get("properties", {})

    rst_lines = []

    rst_lines.append(_rst_title(title, "="))
    rst_lines.append(f".. _{schema_name.lower().replace(' ', '_')}:\n")

    if description:
        rst_lines.append(description + "\n")

    if top_level_required:
        rst_lines.append(".. note::\n")
        req_str = ", ".join(f"``{r}``" for r in top_level_required)
        rst_lines.append(f"   The following top-level properties are **required**: {req_str}.\n")

    if properties:
        rst_lines.append(_rst_section("Properties", "-"))
        for prop_name, prop in properties.items():
            rst_lines.append(
                _render_property(
                    prop_name, prop, schema, top_level_required,
                    depth=2, path=[title],
                    anchor_prefix=f"{schema_name.lower().replace('-', '_')}_",
                )
            )

    return "\n".join(rst_lines)


# Index .rst for all schemas

def build_schemas_index(schema_rst_names: list[str], schemas_dir_name: str) -> str:
    """Build the json_schemas.rst index page."""
    lines = [
        _rst_title("JSON Configurations", "="),
        "This section documents all JSON configuration and data schemas used in the project.\n",
        "Each schema describes the structure, types, required fields, and defaults\n"
        "for the corresponding JSON files.\n",
        ".. toctree::",
        "   :maxdepth: 2",
        "   :caption: Schemas",
        "",
    ]
    for name in sorted(schema_rst_names):
        lines.append(f"   {schemas_dir_name}/{name}")
    lines.append("")
    return "\n".join(lines)


# Patch index.rst

def patch_index_rst(index_path: Path) -> None:
    """Add 'json_schemas' entry to the main index.rst toctree if not present."""
    content = index_path.read_text()

    if "json_schemas" in content:
        print(f"  [skip] json_schemas already present in {index_path}")
        return

    new_content = re.sub(
        r"([ \t]*api\n)",
        r"\1   json_schemas\n",
        content,
        count=1,
    )

    # Fallback: append at end of file if regex didn't match
    if new_content == content:
        new_content = content.rstrip() + "\n   json_schemas\n"

    index_path.write_text(new_content)
    print(f"  [ok] Patched {index_path}")


# Main

def main():
    here = Path(__file__).parent.resolve()
    schema_dir = here / "schema"
    schemas_rst_dir = here / "schema_rst"
    index_rst = here / "index.rst"

    if not schema_dir.exists():
        print(f"ERROR: Schema directory not found: {schema_dir}", file=sys.stderr)
        print( "       Place your JSON schema files in schema/", file=sys.stderr)
        sys.exit(1)
    if not index_rst.exists():
        print(f"ERROR: index.rst not found: {index_rst}", file=sys.stderr)
        sys.exit(1)

    schema_files = sorted(schema_dir.glob("*.json"))
    if not schema_files:
        print(f"WARNING: No JSON schema files found in {schema_dir}")
        sys.exit(0)

    print(f"Found {len(schema_files)} schema file(s) in {schema_dir}\n")

    schemas_rst_dir.mkdir(parents=True, exist_ok=True)
    print(f"[ok] Output directory: {schemas_rst_dir}\n")

    generated_names = []

    for schema_file in schema_files:
        print(f"Processing: {schema_file.name}")
        try:
            schema = json.loads(schema_file.read_text(encoding="utf-8"))
        except json.JSONDecodeError as e:
            print(f"  [error] Could not parse JSON: {e}", file=sys.stderr)
            continue

        rst_name = schema_file.stem.lower().replace("-", "_")
        out_path = schemas_rst_dir / f"{rst_name}.rst"
        out_path.write_text(schema_to_rst(schema, rst_name), encoding="utf-8")
        print(f"  [ok] {out_path}")
        generated_names.append(rst_name)

    index_out = here / "json_schemas.rst"
    index_out.write_text(build_schemas_index(generated_names, schemas_rst_dir.name), encoding="utf-8")
    print(f"\n[ok] Schema index: {index_out}")

    print(f"\nPatching {index_rst} ...")
    patch_index_rst(index_rst)

    print("\nDone.")

if __name__ == "__main__":
    main()