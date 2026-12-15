# Builds the translator's main function table (ft_all.json): the methods of
# the il2cpp section (function_table.py) plus the generated code that sits in
# __text (classify_text.py: invokers, attribute generators, thunks), each
# sized up to the next function start.
#
# usage: python3 -I merge_function_tables.py <GameAssembly arm64> <function_table.json>
#            <classify_text.json> <out.json>
import bisect
import json
import sys

import lief

binary, table_path, classified_path, out_path = sys.argv[1:5]
b = lief.parse(binary)
text = b.get_section("__text")
starts = sorted(set(b.function_starts.functions) | {text.virtual_address + text.size})
table = json.load(open(table_path))
known = {f["addr"] for f in table["functions"]}
functions = list(table["functions"])
for a in json.load(open(classified_path))["generated"]:
    if a not in known:
        end = starts[bisect.bisect_right(starts, a)]
        functions.append({"addr": a, "size": end - a, "name": f"text_{a:x}"})
functions.sort(key=lambda f: f["addr"])
json.dump({"functions": functions, "imports": table["imports"]}, open(out_path, "w"))
print(len(functions), "functions")
