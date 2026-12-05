# Generating the documentation

The documentation is built with Sphinx and covers two parts: the Python API
(auto-generated from docstrings) and the JSON configuration schemas (written manually).

## API documentation

To pick up new or modified Python modules, regenerate the API stubs from `lfc_toolkit/`:

```sh
uv run sphinx-apidoc --output-dir docs/source/api --force --separate --no-toc --module-first src
```

Then add any new top-level modules (files directly inside `src/`) to `docs/source/api.rst` manually.

## JSON schema documentation

JSON schemas are written by hand and live in `docs/source/schema/`. To convert them
to RST and integrate into the Sphinx index, run from `docs/source/`:

```sh
uv run convert_schema_to_rst.py
```

## Building the HTML docs

From `lfc_toolkit/docs/`:

```sh
uv run make html
```

The output will be in `docs/build/html/`. Open `index.html` on a browser.