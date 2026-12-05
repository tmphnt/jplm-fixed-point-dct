"""
Author: André Filipe da Silva Fernandes
Affiliation: Embedded Computing Lab (ECL), Federal University of Santa Catarina (UFSC)
Contributors:
    - Ismael Seidel (ismael.seidel@ufsc.br) 

Description:
    This module is used to parse enumerations and their documentation.
"""


import pyparsing as pp 
from itertools import chain
from pathlib import Path
from dataclasses import dataclass

@dataclass
class EnumItem:
    key: str = ""
    value: str = ""
    comment: str = ""

    def is_complete(self) -> bool:
        return self.key and self.value

def attributions_callback(tokens):
    attributions = []
    enum_item = EnumItem()

    next_is_rhs = False
    next_is_comment = False

    for token in tokens:
        if token == "=":
            next_is_rhs = True
        elif token in ["//", "//!<"]:
            next_is_comment = True
        elif next_is_rhs:
            enum_item.value = token
            next_is_rhs = False
        elif next_is_comment:
            enum_item.comment += token + "\n"
            next_is_comment = False
        elif enum_item.is_complete():
            attributions.append(enum_item)
            enum_item = EnumItem()
            enum_item.key = token
        else:
            enum_item.key = token

    if enum_item.is_complete():
        attributions.append(enum_item)        

    return attributions

def get_enum_grammar(enum_name: str):
    comment = pp.one_of("// //!<") + pp.SkipTo(pp.line_end)
    identifier = pp.Word(pp.alphas, pp.alphanums + "_")
    enum_signature = (
        pp.Literal("enum") 
        + pp.Literal("class") 
        + pp.Literal(enum_name) 
        + pp.Optional(
            pp.Literal(":")
            + identifier
        )
    )

    attribution = identifier + pp.Literal("=") + pp.Word(pp.alphanums)
    attributions = pp.delimited_list(pp.ZeroOrMore(comment) + attribution, allow_trailing_delim=True)+pp.ZeroOrMore(comment)
    attributions.add_parse_action(attributions_callback)

    final_grammar = (
        pp.Suppress(enum_signature + pp.Literal("{"))
        + attributions
        + pp.Suppress(pp.Literal("}"))
    )

    return final_grammar


def find_enum(enum_name: str) -> list[EnumItem]:
    path = Path("../../")
    grammar = get_enum_grammar(enum_name)

    for path in chain(path.rglob("*.cpp"), path.rglob("*.h")):
        try:
            code = path.read_text()
        except:
            continue

        if not enum_name in code:
            continue

        attrs = grammar.search_string(path.read_text())
        if attrs:
            return attrs[0]
    
    return []

# attrs = find_enum("RateControlAlgorithm")
# for i in attrs:
#     print(i)