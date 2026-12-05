# Minimal makefile for Sphinx documentation
SPHINXOPTS    ?=
SPHINXBUILD   ?= sphinx-build
SOURCEDIR     = source
BUILDDIR      = build
APIDOC_SRC    = ../src
APIDOC_OUT    = source/api
README_SRC    = ../../README.md
README_TMP    = source/_readme_processed.md
CLI_SRC       = ../../CLI.md
CLI_TMP       = source/_cli_processed.md

help:
	@$(SPHINXBUILD) -M help "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS) $(O)

.PHONY: help apidoc preprocess clean html Makefile

apidoc:
	sphinx-apidoc \
		--output-dir $(APIDOC_OUT) \
		--force \
		--separate \
		--no-toc \
		--module-first \
		$(APIDOC_SRC)
	@bash -c '\
		for f in $(APIDOC_OUT)/src.*.rst; do \
			modname=$$(basename "$$f" .rst | sed "s/^src\.//"); \
			len=$${#modname}; \
			underline=$$(python3 -c "print(\"=\"*$$len)"); \
			sed -i "1s/.*/$$modname/" "$$f"; \
			sed -i "2s/.*/$$underline/" "$$f"; \
			sed -i "s/ package$$//;s/ module$$//" "$$f"; \
		done; \
		echo "apidoc done."\
	'

preprocess:
	@echo "Preprocessing README.md for Sphinx..."
	@python3 -c "\
import re, pathlib;\
src = pathlib.Path('$(README_SRC)').read_text();\
\
src = re.sub(r'\[TOC\]', '\`\`\`{contents}\n:depth: 2\n\`\`\`', src);\
\
src = re.sub(\
    r'^> :warning: (.+)$$',\
    lambda m: ':::{warning}\n' + m.group(1) + '\n:::',\
    src, flags=re.MULTILINE);\
\
src = re.sub(\
    r'^> :information_source: (.+)$$',\
    lambda m: ':::{note}\n' + m.group(1) + '\n:::',\
    src, flags=re.MULTILINE);\
\
src = re.sub(r'\[([^\]]+)\]\(CLI\.md\)', lambda m: '[' + m.group(1) + '](CLI.html)', src);\
\
pathlib.Path('$(README_TMP)').write_text(src);\
print('Done -> $(README_TMP)');\
"
	@python3 -c "\
import re, pathlib;\
src = pathlib.Path('$(CLI_SRC)').read_text();\
\
src = re.sub(r'\[TOC\]', '\`\`\`{contents}\n:depth: 2\n\`\`\`', src);\
\
src = re.sub(\
    r'^> :warning: (.+)$$',\
    lambda m: ':::{warning}\n' + m.group(1) + '\n:::',\
    src, flags=re.MULTILINE);\
\
src = re.sub(\
    r'^> :information_source: (.+)$$',\
    lambda m: ':::{note}\n' + m.group(1) + '\n:::',\
    src, flags=re.MULTILINE);\
\
pathlib.Path('$(CLI_TMP)').write_text(src);\
print('Done -> $(CLI_TMP)');\
"

html: apidoc preprocess
	@$(SPHINXBUILD) -M html "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS) $(O)

clean:
	@$(SPHINXBUILD) -M clean "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS) $(O)
	rm -rf $(APIDOC_OUT)
	rm -f $(README_TMP) $(CLI_TMP)

%: Makefile
	@$(SPHINXBUILD) -M $@ "$(SOURCEDIR)" "$(BUILDDIR)" $(SPHINXOPTS) $(O)