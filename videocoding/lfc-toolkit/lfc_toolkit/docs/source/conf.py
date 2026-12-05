import os
import sys

sys.path.insert(0, os.path.abspath('../../'))

project = 'Light Field Coding Toolkit'
copyright = 'JPEG Pleno Light Field Coding Toolkit (LFC Toolkit) Project Authors. All rights reserved. 2026.'
author = 'JPEG Pleno'
release = 'v1.0.0'

extensions = [
    'sphinx.ext.autodoc',
    'sphinx.ext.napoleon',
    'sphinx.ext.viewcode',
    'sphinx.ext.autosummary',
    'myst_parser'
]

add_module_names = False

autodoc_default_options = {
    'members':          True,
    'undoc-members':    True,
    'show-inheritance': True,
    'member-order':     'bysource',
}

autodoc_mock_imports = []

autodoc_typehints = 'description'

python_use_unqualified_type_names = True

napoleon_google_docstring         = True
napoleon_numpy_docstring          = True
napoleon_include_init_with_doc    = True
napoleon_include_private_with_doc = False
napoleon_use_param                = True
napoleon_use_returns              = True

autosummary_generate = True

templates_path   = ['_templates']
exclude_patterns = ['_build', 'Thumbs.db', '.DS_Store']

html_theme       = 'sphinx_rtd_theme'
html_static_path = ['_static']
html_css_files   = ['custom.css']
html_use_index   = False

myst_all_links_external = True
myst_enable_extensions = [
    "colon_fence",
    "substitution",
]
myst_heading_anchors = 3

html_theme_options = {
    'navigation_depth':    4,
    'collapse_navigation': False,
    'titles_only':         False,
}

source_suffix = {
    '.rst': 'restructuredtext',
    '.md':  'markdown',
}