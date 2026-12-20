#!/usr/bin/env python3
"""
Extracts Norwegian game strings from TextAdventure C++ source files
into lang/no.json, ready to duplicate & translate into lang/en.json.
"""

import json
import re
from pathlib import Path

SRC_DIR = Path("src")
OUT_FILE = Path("lang/no.json")
NO_FILE = OUT_FILE
EN_FILE = Path("lang/en.json")


def strip_comments(code: str) -> str:
    """Removes // line comments while preserving strings and R"(...)" blocks."""
    out = []
    i, n = 0, len(code)
    while i < n:
        # Raw string literal R"(...)"
        if code[i : i + 3] == 'R"(':
            end = code.find(')"', i + 3)
            if end == -1:
                out.append(code[i:])
                break
            out.append(code[i : end + 2])
            i = end + 2
        # Normal string literal "..."
        elif code[i] == '"':
            j = i + 1
            while j < n:
                if code[j] == "\\":
                    j += 2
                    continue
                if code[j] == '"':
                    j += 1
                    break
                j += 1
            out.append(code[i:j])
            i = j
        # Line comment //
        elif code[i : i + 2] == "//":
            end = code.find("\n", i)
            if end == -1:
                break
            i = end
        else:
            out.append(code[i])
            i += 1
    return "".join(out)


def find_matching_brace(text: str, open_idx: int) -> int:
    """Finds the matching '}' for '{' at open_idx, ignoring braces inside strings."""
    depth = 0
    i, n = open_idx, len(text)
    while i < n:
        if text[i : i + 3] == 'R"(':
            end = text.find(')"', i + 3)
            i = (end + 2) if end != -1 else n
            continue
        if text[i] == '"':
            i += 1
            while i < n:
                if text[i] == "\\":
                    i += 2
                    continue
                if text[i] == '"':
                    i += 1
                    break
                i += 1
            continue
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return i
        i += 1
    return -1


def parse_cpp_string_expr(expr: str) -> str:
    """Evaluates adjacent C++ string literals ("a"\n"b") and R"(...)" blocks."""
    expr = expr.strip()
    if expr.startswith('R"(') and expr.endswith(')"'):
        return expr[3:-2]

    parts = []
    i, n = 0, len(expr)
    while i < n:
        if expr[i] == '"':
            j = i + 1
            buf = []
            while j < n:
                ch = expr[j]
                if ch == "\\" and j + 1 < n:
                    nxt = expr[j + 1]
                    escapes = {"n": "\n", "t": "\t", "r": "\r", '"': '"', "\\": "\\"}
                    buf.append(escapes.get(nxt, nxt))
                    j += 2
                    continue
                if ch == '"':
                    j += 1
                    break
                buf.append(ch)
                j += 1
            parts.append("".join(buf))
            i = j
        else:
            i += 1
    return "".join(parts)


def parse_string_list(brace_block: str) -> list[str]:
    """Parses { "a", "b", "c" } into a Python list of strings."""
    items = []
    i, n = 0, len(brace_block)
    while i < n:
        if brace_block[i] == '"':
            j = i + 1
            while j < n:
                if brace_block[j] == "\\":
                    j += 2
                    continue
                if brace_block[j] == '"':
                    j += 1
                    break
                j += 1
            items.append(parse_cpp_string_expr(brace_block[i:j]))
            i = j
        else:
            i += 1
    return items


def extract_fields(block: str) -> dict[str, str | list]:
    """Extracts top-level .field = value pairs inside a { ... } struct block."""
    fields = {}
    i, n = 1, len(block) - 1  # skip outer { and }
    while i < n:
        # Look for .identifier =
        m = re.search(r"\.([a-zA-Z_][a-zA-Z0-9_]*)\s*=", block[i:n])
        if not m:
            break
        field_name = m.group(1)
        val_start = i + m.end()
        while val_start < n and block[val_start].isspace():
            val_start += 1

        if val_start >= n:
            break

        # Nested brace block { ... }
        if block[val_start] == "{":
            end_brace = find_matching_brace(block, val_start)
            if end_brace != -1:
                fields[field_name] = block[val_start : end_brace + 1]
                i = end_brace + 1
                continue

        # Raw string literal R"(...)"
        if block[val_start : val_start + 3] == 'R"(':
            end_raw = block.find(')"', val_start + 3)
            if end_raw != -1:
                fields[field_name] = parse_cpp_string_expr(block[val_start : end_raw + 2])
                i = end_raw + 2
                continue

        # Standard string literal (possibly multi-line concatenated)
        if block[val_start] == '"':
            j = val_start
            while j < n:
                while j < n and block[j].isspace():
                    j += 1
                if j < n and block[j] == '"':
                    j += 1
                    while j < n:
                        if block[j] == "\\":
                            j += 2
                            continue
                        if block[j] == '"':
                            j += 1
                            break
                        j += 1
                else:
                    break
            fields[field_name] = parse_cpp_string_expr(block[val_start:j])
            i = j
            continue

        # Scalar value (int, bool, identifier) -> skip to next comma at depth 0
        comma = block.find(",", val_start)
        i = (comma + 1) if comma != -1 else n

    return fields


def split_top_level_structs(array_block: str) -> list[str]:
    """Splits { { ... }, { ... } } into individual top-level struct blocks."""
    structs = []
    i, n = 1, len(array_block) - 1
    while i < n:
        if array_block[i] == "{":
            end = find_matching_brace(array_block, i)
            if end == -1:
                break
            structs.append(array_block[i : end + 1])
            i = end + 1
        else:
            i += 1
    return structs


def extract_vector_structs(code: str, pattern: str) -> list[dict]:
    """Finds a std::vector<...> var = { ... }; declaration and parses each struct."""
    m = re.search(pattern, code)
    if not m:
        return []
    brace_start = code.find("{", m.end() - 1)
    brace_end = find_matching_brace(code, brace_start)
    if brace_start == -1 or brace_end == -1:
        return []
    raw_structs = split_top_level_structs(code[brace_start : brace_end + 1])
    return [extract_fields(s) for s in raw_structs]


def slugify(text: str) -> str:
    """Creates a stable ASCII key fallback from a Norwegian name."""
    s = text.lower().strip()
    for a, b in [("æ", "ae"), ("ø", "oe"), ("å", "aa")]:
        s = s.replace(a, b)
    s = re.sub(r"[^a-z0-9]+", "_", s).strip("_")
    return s or "unnamed"


def extract_items(item_cpp: Path) -> tuple[dict, dict]:
    code = strip_comments(item_cpp.read_text(encoding="utf-8"))
    items_out, recipes_out = {}, {}

    for raw in extract_vector_structs(code, r"itemDatabase\s*=\s*\{"):
        name = raw.get("name")
        if not isinstance(name, str) or not name:
            continue
        key = raw.get("id") or slugify(name)
        entry = {"name": name}
        for field in (
            "description",
            "consumeText",
            "throwHitText",
            "throwFilledText",
            "throwEmptyText",
            "throwAcReductionText",
        ):
            if isinstance(raw.get(field), str) and raw[field]:
                entry[field] = raw[field]
        items_out[key] = entry

    for idx, raw in enumerate(extract_vector_structs(code, r"recipeDatabase\s*=\s*\{")):
        res = raw.get("resultItem", f"recipe_{idx}")
        key = raw.get("id") or slugify(res)
        entry = {"resultItem": res}
        for field in ("craftText", "category", "stationName", "hint"):
            if isinstance(raw.get(field), str) and raw[field]:
                entry[field] = raw[field]
        recipes_out[key] = entry

    return items_out, recipes_out


def extract_rooms(floor_files: list[Path]) -> dict:
    rooms_out = {}
    for path in sorted(floor_files):
        code = strip_comments(path.read_text(encoding="utf-8"))
        for raw in extract_vector_structs(code, r"getFloor\w*Rooms\(\)\s*\{[\s\S]*?rooms\s*=\s*\{"):
            room_id = raw.get("id")
            if not isinstance(room_id, str) or not room_id:
                continue
            entry = {}
            for field in ("name", "description", "fillText"):
                if isinstance(raw.get(field), str) and raw[field]:
                    entry[field] = raw[field]

            # Scenery entries: { {"alias1", "alias2"}, "description", ... }
            if "scenery" in raw and isinstance(raw["scenery"], str):
                scenery_list = []
                for s_block in split_top_level_structs(raw["scenery"]):
                    parts = split_top_level_structs(s_block)
                    aliases = parse_string_list(parts[0]) if parts else []
                    # Extract strings after the alias list
                    after = s_block[s_block.find("}") + 1 :] if "}" in s_block else ""
                    texts = parse_string_list(after)
                    if aliases or texts:
                        scenery_list.append({
                            "aliases": aliases,
                            "description": texts[0] if texts else "",
                        })
                if scenery_list:
                    entry["scenery"] = scenery_list

            # Interactables
            if "interactables" in raw and isinstance(raw["interactables"], str):
                inter_out = {}
                for i_block in split_top_level_structs(raw["interactables"]):
                    ifields = extract_fields(i_block)
                    iid = ifields.get("id")
                    if not isinstance(iid, str):
                        continue

                    ientry = {}
                    if isinstance(ifields.get("nouns"), str):
                        ientry["nouns"] = parse_string_list(ifields["nouns"])
                    if isinstance(ifields.get("commands"), str):
                        ientry["commands"] = parse_string_list(ifields["commands"])

                    for field in (
                        "lockedText",
                        "noSolutionText",
                        "alreadySolvedText",
                        "solvedText",
                        "rewardText",
                    ):
                        if isinstance(ifields.get(field), str) and ifields[field]:
                            ientry[field] = ifields[field]

                    if isinstance(ifields.get("solutions"), str):
                        solutions = []
                        for solution_block in split_top_level_structs(ifields["solutions"]):
                            solution_fields = extract_fields(solution_block)
                            solution_entry = {}

                            if isinstance(solution_fields.get("verbs"), str):
                                solution_entry["verbs"] = parse_string_list(
                                    solution_fields["verbs"]
                                )

                            for field in ("startText", "successText", "failText"):
                                if (
                                    isinstance(solution_fields.get(field), str)
                                    and solution_fields[field]
                                ):
                                    solution_entry[field] = solution_fields[field]

                            if solution_entry:
                                solutions.append(solution_entry)

                        if solutions:
                            ientry["solutions"] = solutions

                    inter_out[iid] = ientry

                if inter_out:
                    entry["interactables"] = inter_out

            rooms_out[room_id] = entry

    return rooms_out


def extract_monsters(monster_cpp: Path) -> dict:
    code = strip_comments(monster_cpp.read_text(encoding="utf-8"))
    monsters_out = {}
    match = re.search(r"db\s*=\s*{", code)
    if not match:
        return monsters_out

    brace_start = code.find("{", match.end() - 1)
    brace_end = find_matching_brace(code, brace_start)
    if brace_start == -1 or brace_end == -1:
        return monsters_out

    level_blocks = split_top_level_structs(code[brace_start : brace_end + 1])
    for level_block in level_blocks:
        # Each level entry is { 1, { {monster1}, {monster2} } }
        inner_lists = split_top_level_structs(level_block)
        if not inner_lists:
            continue

        for monster_block in split_top_level_structs(inner_lists[0]):
            raw = extract_fields(monster_block)
            name = raw.get("name")
            if not isinstance(name, str) or not name:
                continue

            key = raw.get("id") or slugify(name)
            entry = {"name": name}
            for field in ("description", "attackMessage", "fieldNote"):
                if isinstance(raw.get(field), str) and raw[field]:
                    entry[field] = raw[field]

            if isinstance(raw.get("specialMove"), str):
                special_move = extract_fields(raw["specialMove"])
                entry["specialMove"] = {
                    key: special_move[key]
                    for key in (
                        "name",
                        "message",
                        "saveSuccessText",
                        "saveFailText",
                        "statusName",
                    )
                    if isinstance(special_move.get(key), str) and special_move[key]
                }

            if isinstance(raw.get("phraseTrigger"), str):
                phrase_trigger = extract_fields(raw["phraseTrigger"])
                entry["phraseTrigger"] = {
                    key: phrase_trigger[key]
                    for key in ("phrase", "message", "mimirComment")
                    if isinstance(phrase_trigger.get(key), str) and phrase_trigger[key]
                }

            monsters_out[key] = entry

    return monsters_out


def extract_npcs(npc_cpp: Path) -> dict:
    code = strip_comments(npc_cpp.read_text(encoding="utf-8"))
    npcs_out = {}

    # Split by std::unique_ptr create...()
    for match in re.finditer(
        r"std::unique_ptr\s*(?:<[^;{}]+>)?\s+(create[a-zA-Z0-9_]+)\s*\(\)", code
    ):
        fn_name = match.group(1)
        fn_start = code.find("{", match.end())
        if fn_start == -1:
            continue

        fn_end = find_matching_brace(code, fn_start)
        if fn_end == -1:
            continue

        body = code[fn_start:fn_end]
        entry = {}
        for field in ("name", "description", "vestReaction"):
            field_match = re.search(rf"->{field}\s*=\s*", body)
            if field_match:
                # Reuse extract_fields by wrapping from the field's assignment.
                snippet = (
                    "{ ."
                    + field
                    + " = "
                    + body[field_match.end() : field_match.end() + 4000]
                    + " }"
                )
                parsed = extract_fields(snippet)
                if isinstance(parsed.get(field), str) and parsed[field]:
                    entry[field] = parsed[field]

        # Extract dialogue nodes (push_back({ ... }) or dialogueTree = { ... }).
        nodes = []
        for push_match in re.finditer(r"dialogueTree\.push_back\s*\(\s*{", body):
            node_start = body.find("{", push_match.end() - 1)
            node_end = find_matching_brace(body, node_start)
            if node_start != -1 and node_end != -1:
                nodes.append(body[node_start : node_end + 1])

        dialogue_match = re.search(r"dialogueTree\s*=\s*{", body)
        if dialogue_match:
            dialogue_start = body.find("{", dialogue_match.end() - 1)
            dialogue_end = find_matching_brace(body, dialogue_start)
            if dialogue_start != -1 and dialogue_end != -1:
                nodes.extend(
                    split_top_level_structs(body[dialogue_start : dialogue_end + 1])
                )

        parsed_nodes = []
        for node_block in nodes:
            # First string in node is npcText (positional or .npcText =).
            node_fields = extract_fields(node_block)
            npc_text = node_fields.get("npcText")
            if not isinstance(npc_text, str):
                first_string_match = re.search(
                    r'^\{\s*((?:"(?:\\.|[^"\\])*"\s*)+)', node_block
                )
                if first_string_match:
                    npc_text = parse_cpp_string_expr(first_string_match.group(1))

            # Options list is the inner { { .playerText = ... }, ... }.
            inner_lists = split_top_level_structs(node_block)
            options_out = []
            if inner_lists:
                for option_block in split_top_level_structs(inner_lists[-1]):
                    option_fields = extract_fields(option_block)
                    if isinstance(option_fields.get("playerText"), str):
                        options_out.append(option_fields["playerText"])

            parsed_nodes.append({"npcText": npc_text or "", "options": options_out})

        if parsed_nodes:
            entry["dialogue"] = parsed_nodes

        npcs_out[fn_name] = entry

    return npcs_out



def extract_lore_books(cmd_items_cpp: Path) -> dict:
    """Extract LoreBook entries from getLoreBooks() in Cmd_Items.cpp."""
    code = strip_comments(cmd_items_cpp.read_text(encoding="utf-8"))
    books_out = {}

    pattern = r"getLoreBooks\(\)\s*\{[\s\S]*?books\s*=\s*\{"
    for raw in extract_vector_structs(code, pattern):
        item_name = raw.get("itemName")
        flag_name = raw.get("flagName")
        key = raw.get("id") or flag_name
        if not key and isinstance(item_name, str):
            key = slugify(item_name)
        if not key:
            continue

        entry = {}
        for field in ("header", "subtitle", "insightText", "damageText"):
            if isinstance(raw.get(field), str) and raw[field]:
                entry[field] = raw[field]

        paragraphs = raw.get("paragraphs")
        if isinstance(paragraphs, str):
            entry["paragraphs"] = parse_string_list(paragraphs)

        books_out[key] = entry

    return books_out


def extract_jira_tickets(player_pc_cpp: Path) -> dict:
    """Extract positional JiraTicket entries from getJiraTickets()."""
    code = strip_comments(player_pc_cpp.read_text(encoding="utf-8"))
    tickets_out = {}

    match = re.search(
        r"getJiraTickets\(\)\s*\{[\s\S]*?tickets\s*=\s*\{", code
    )
    if not match:
        return tickets_out

    brace_start = code.find("{", match.end() - 1)
    if brace_start == -1:
        return tickets_out
    brace_end = find_matching_brace(code, brace_start)
    if brace_end == -1:
        return tickets_out

    for ticket_block in split_top_level_structs(code[brace_start : brace_end + 1]):
        strings = parse_string_list(ticket_block)
        if len(strings) >= 3 and strings[0].startswith("JIRA-"):
            tickets_out[strings[0]] = {
                "title": strings[1],
                "description": strings[2],
            }

    return tickets_out


def report_missing_en(no_bundle: dict) -> None:
    """Report extracted keys that do not yet exist in the English bundle."""
    if not EN_FILE.exists():
        return

    en_bundle = json.loads(EN_FILE.read_text(encoding="utf-8"))
    missing = []
    sections = (
        "items",
        "recipes",
        "lore_books",
        "jira_tickets",
        "rooms",
        "monsters",
        "npcs",
    )
    for section in sections:
        no_section = no_bundle.get(section, {})
        en_section = en_bundle.get(section, {})
        for key in no_section:
            if key not in en_section:
                missing.append(f"{section}.{key}")

    if missing:
        print(
            f"\n[i18n] {len(missing)} keys in lang/no.json "
            "are not yet in lang/en.json:"
        )
        for key in missing[:20]:
            print(f"  - {key}")
        if len(missing) > 20:
            print(f"  ... and {len(missing) - 20} more.")



def main() -> None:
    """Extract all supported string sections and write the Norwegian bundle."""
    required_files = {
        "items": SRC_DIR / "Item.cpp",
        "monsters": SRC_DIR / "Monster.cpp",
        "npcs": SRC_DIR / "NPC.cpp",
    }
    missing = [str(path) for path in required_files.values() if not path.is_file()]
    if missing:
        raise FileNotFoundError(
            "Required source file(s) not found: " + ", ".join(missing)
        )

    items, recipes = extract_items(required_files["items"])
    rooms = extract_rooms(list(SRC_DIR.glob("Floor*.cpp")))
    monsters = extract_monsters(required_files["monsters"])
    npcs = extract_npcs(required_files["npcs"])

    lore_path = SRC_DIR / "Cmd_Items.cpp"
    jira_path = SRC_DIR / "PlayerPC.cpp"
    lore_books = extract_lore_books(lore_path) if lore_path.is_file() else {}
    jira_tickets = extract_jira_tickets(jira_path) if jira_path.is_file() else {}

    # Preserve manually maintained sections from the existing Norwegian bundle.
    existing = {}
    if NO_FILE.exists():
        existing = json.loads(NO_FILE.read_text(encoding="utf-8"))

    bundle = {
        "_meta": {
            "language": "no",
            "note": "Auto-extracted baseline. Copy to lang/en.json to translate.",
        },
        "ui": existing.get("ui", {}),
        "verb_groups": existing.get("verb_groups", {}),
        "items": items,
        "recipes": recipes,
        "lore_books": lore_books,
        "jira_tickets": jira_tickets,
        "rooms": rooms,
        "monsters": monsters,
        "npcs": npcs,
    }

    NO_FILE.parent.mkdir(parents=True, exist_ok=True)
    NO_FILE.write_text(
        json.dumps(bundle, indent=2, ensure_ascii=False) + "\n",
        encoding="utf-8",
    )

    print(
        f"Extracted {len(items)} items, {len(recipes)} recipes, "
        f"{len(lore_books)} lore books, {len(jira_tickets)} Jira tickets, "
        f"{len(rooms)} rooms, {len(monsters)} monsters, "
        f"{len(npcs)} NPCs -> {NO_FILE}"
    )
    report_missing_en(bundle)


if __name__ == "__main__":
    main()
