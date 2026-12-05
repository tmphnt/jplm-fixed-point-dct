"""
Authors: André Filipe da Silva Fernandes, Ismael Seidel (ismael.seidel@ufsc.br)
Affiliation: Embedded Computing Lab (ECL), Federal University of Santa Catarina (UFSC)

Description:
    This module is used to generate the documentation for JPLM encoder interface.
"""

import re
import json
import sys
import os
from typing import Dict, Any

import pprint
from enum_reader import find_enum

# def create_json_schema(config_dict):

def convert_type(py_type):
        type_mapping = {
            "string": "string",
            "integer": "integer",
            "boolean": "boolean",
            "array": "array",
            "object": "object",
            "number": "number",
            "uint32_t": "integer",
            "double": "number",
            "bool": "boolean",
            "enum": "enum" 
        }
        return type_mapping.get(py_type, "string")  # Default to string if not recognized
    
def parse_node(node):
    if isinstance(node, dict) and "type" in node:
        # type = convert_type(node["type"])
        is_required = node.get("default") is None
        property_schema = {
            "type": convert_type(node["type"]),
            "description": node.get("description")
        }
        if node["type"] == "uint32_t":
            property_schema["exclusiveMinimum"] = 0
        if "default" in node and node["default"] is not None:
            property_schema["default"] = node.get("default")
        if "anyOf" in node:
            property_schema["anyOf"] = node.get("anyOf")
        return property_schema, is_required
    elif isinstance(node, dict):
        properties = dict()
        required = []
        for key, value in node.items():
            property_schema, is_req = parse_node(value)
            properties[key] = property_schema
            if is_req:
                required.append(key)
        schema = {
                "type": "object",
                "properties": properties
            }
        if len(required) > 0:
            schema["required"] = required
        return schema, False
        # properties = {key: parse_node(value) for key, value in node.items()}
        # return {
        #     "type": "object",
        #     "properties": properties
        # }
    else:
        raise ValueError("Unexpected node format")


def get_enum_values(enum_name):
    print(f"Getting enum values for {enum_name}")
    found_enum_values = find_enum(enum_name)
    enum_values = list()

    for v in found_enum_values:
        enum_values.append({
            "title": v.key,
            "const": v.value,
            "description": v.comment
        })
    return enum_values


def parse_cpp_file(file_path: str) -> Dict[str, Any]:
    with open(file_path, 'r') as file:
        cpp_code = file.read()

    # Regular expression to match the add_cli_json_option calls
    option_pattern = r'this->add_cli_json_option\((.*?)\}\);'
    matches = re.findall(option_pattern, cpp_code, re.DOTALL)

    # print(len(matches))

    
    configurations = {}

    for match in matches:

        # Extract components from the match
        
        # print(match)

        opattern = r'\"(.*?)\"|([^\s,]+)'

        omatches = re.findall(opattern, match)


        description=""
        # print(omatches)
        for item in omatches[2:]:
            if len(item[0]) != 0:
                description+=item[0]+" "
            else:
                break
        cleaned_description = ' '.join(description.split())
        # print(cleaned_description)


        lambda_body_pattern = r'\[.*?\]\(.*?\)\s*->\s*.*?{(.*?)}'
        match_lambda = re.findall(lambda_body_pattern, match, re.DOTALL)
        # print(match_lambda[0].strip())


        json_lambda = match_lambda[0].strip()
        type_pattern = r'\.get<((.*?))>'
        type_match = re.search(type_pattern, json_lambda)
        # print("xxx", json_lambda)
        # print(type_match)
        detected_type = None
        if type_match:
            detected_type=type_match.group(1)
        if detected_type == "std::string":
            detected_type = "string"


        enum_values = None
        if 'get_valid_enumerated_options_str' in match:
            enum_pattern = r'get_valid_enumerated_options_str<((.*?))>'
            enum_match = re.search(enum_pattern, match)
            print("Has enum!")
            if enum_match:
                enum_name = enum_match.group(1)
                enum_values = get_enum_values(enum_name)
                # detected_type = "enum"
            enums_to_exclude = []
            enum_pattern_exclude = r'get_valid_enumerated_options_str<.*>\({((.|\n)*)}\)'
            enum_match = re.search(enum_pattern_exclude, match)
            if enum_match:
                print(f"Has something to exclude!!! {enum_name}")
                enum_exclude = enum_match.group(1)
                enum_exclude = " ".join(enum_exclude.split())
                enums_to_exclude = [s.strip().removeprefix(f"{enum_name}::") for s in enum_exclude.split(',')]
            for enum_to_exclude in enums_to_exclude:
                print("Excluding enum value", enum_to_exclude)
                for e in enum_values:
                    if e['title'] == enum_to_exclude:
                        enum_values.remove(e)
                # enum_values.remove(enum_to_exclude)
            if enum_name == "JpegPlenoPart":
                print("part")
                # exit(0)

            # exit(0)


        for i in range(len(match_lambda)):
            print(len(match_lambda), match_lambda[i])


        default_lambda = match_lambda[-1].strip()
        return_value_pattern = r'return\s+"(.*?)";'
        match_return_value_pattern = re.search(return_value_pattern, default_lambda)
        # print("Default lambda", default_lambda)
        default_value=None
        if match_return_value_pattern:
            default_value=match_return_value_pattern.group(1)
            print("detected_type", detected_type)
            if detected_type == "uint32_t":
                default_value=int(default_value)
            if detected_type == "double":
                default_value=float(default_value)
            if detected_type == "boolean":
                if default_value == "true":
                    default_value=True
                else:
                    default_value=False
            print(default_value)
        else:
            print("No return found...")

        print("-----")
        components = match.split(",")



        print(omatches)
        print(omatches[0])

        m_long = re.search(r'"(--[\w\-_]+)"', omatches[0][1])
        long_option = None
        if m_long:
            long_option  = "`"+m_long.group(1)+"`"
        short_option = "`"+omatches[1][0]+"`"



        print("Short option:", short_option)
        print("Long option:", long_option)
        print("Description:", cleaned_description)
        print("Default value:", default_value)
        print("Type:", detected_type)

        complete_description = cleaned_description

        complete_description += "\n"

        complete_description += f"Equivalent to CLI options {short_option} and {long_option}."
        
        current_configuration = {
            "description": complete_description,
            "type": detected_type,
            "default": default_value
        }

        if enum_values:
            current_configuration["anyOf"] = enum_values
        
        pattern1 = r'conf\.contains\("([^"]+)"\)'
        match1 = re.search(pattern1, json_lambda)
        if match1:
            configuration_name =match1.group(1)
            configurations[configuration_name]=current_configuration

        pattern2 = r'at\("([^"]+)"\)'
        matches2 = re.findall(pattern2, json_lambda)
        current_level = configurations
        for key in matches2[:-1]:
            if key not in current_level:
                current_level[key] = {}
            current_level = current_level[key]

        if matches2:
            current_level[matches2[-1]] = current_configuration
            pprint.pprint(configurations[matches2[0]])

        # for match2 in matches2:
        #     if match2 not in configurations:
        #         configurations[match2]=dict()



        print("#################")



    return configurations

def main(file_paths: list):
    all_schema = {}

    schema = {
        "$schema": "http://json-schema.org/draft-07/schema#",
        "title": "JPLM JSON configuration file format",
        "description": "This is the format of JSON configuration files for JPLM encoder.\nThe `required` fields are mandatory, but can be passed either via the JSON configuration file or via Command Line Interface (CLI).\n The CLI equivalencies are listed in the descriptions. ",
        "type": "object",
        "properties": {}
    }
    
    # 

    configurations = dict()

    for file_path in file_paths:
        configuration = parse_cpp_file(file_path)
        configurations.update(configuration)
        # Merge the schemas into the final schema
        # for key, value in schema.items():
        #     if key in all_schema:
        #         all_schema[key].update(value)
        #     else:
        #         all_schema[key] = value

    schema["properties"] = dict()
    required = list()

    for key, value in configurations.items():
        prop, req = parse_node(value)
        if req:
            required.append(key)
        schema["properties"][key] = prop

    if len(required) > 0:
        schema["required"] = required
    # {key: parse_node(value)[0] for key, value in configurations.items()}

    # Output the expected JSON schema
    print(json.dumps(schema, indent=1))
    with open("schema.json", "w") as json_file:
        json.dump(schema, json_file, indent=1)

if __name__ == "__main__":

    app_path = os.getcwd() + "/../source/App/"

    cpp_files = [
        app_path+"Common/Configuration/JPLMAppConfiguration.cpp",
        app_path+"Encoder/Configuration/JPLMAppEncoderConfiguration.cpp",
        app_path+"Encoder/Configuration/JPLMAppEncoderConfigurationLightField.cpp",
        app_path+"Encoder/Configuration/JPLMAppEncoderConfigurationLightField4DTransformMode.cpp"
    ]    

    main(cpp_files)