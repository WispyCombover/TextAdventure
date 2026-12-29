import json
import os
import re
from pathlib import Path
from google import genai  # pip install google-genai (krever GEMINI_API_KEY i env)

client = genai.Client()

SYSTEM_PROMPT = """
You are localizing a satirical, witty D&D-inspired IT office text adventure ('Mimir OS') from Norwegian to idiomatic, punchy IT-industry English.

STRICT RULES:
1. Return ONLY valid JSON matching the exact input structure and keys. NEVER translate JSON keys.
2. Preserve ALL placeholders verbatim: {name}, {ADDR}, {item}, {roll}, {dc}, {damage}, {target}, {hp}, {maxHp}, {heal}, {balance}, {spell}, {level}, {monster}, {query}, {context}.
3. Keep programming commands, Unix spells, and error codes authentic (e.g., 'PC LOAD LETTER', 'sudo !!', 'git push --force', 'Segmentation fault').
4. Use this consistent glossary:
   - båndbredde -> bandwidth
   - kaffekopp -> coffee mug
   - gummiand -> rubber duck
   - mellomleder -> middle manager
   - lavthengende frukter -> low-hanging fruit
   - takhøyde -> psychological safety / open-door culture
   - EDB-avdelingen -> EDP Department (Electronic Data Processing)
   - HMS -> HSE (Health, Safety & Environment)
   - Postmottaket -> The Mailroom
   - Papirarkivet -> The Paper Archive
   - Stormaskinhallen / Skymigreringshallen -> The Cloud Migration Hall
   - Kjerneslusen -> The Core Airlock
   - Kjernesalen -> The Core Sanctum
   - Utrullingsterrassen -> The Deployment Terrace
   - Synergiens Manifest -> The Synergy Manifesto
5. For 'verbs' arrays in room interactables, include natural English verbs matching the prompt (e.g., 'take', 'use', 'open', 'smash', 'read', 'approve', 'reject', 'synergy').
"""

PLACEHOLDER_RE = re.compile(r"\{[a-zA-Z0-9_]+\}")

def check_placeholders(src, dst):
    src_ph = set(PLACEHOLDER_RE.findall(json.dumps(src)))
    dst_ph = set(PLACEHOLDER_RE.findall(json.dumps(dst)))
    missing = src_ph - dst_ph
    if missing:
        print(f"WARNING: Missing placeholders {missing}")

def translate_chunk(data_chunk):
    response = client.models.generate_content(
        model="gemini-2.5-pro",
        contents=f"{SYSTEM_PROMPT}\n\nTranslate the string values in this JSON object to English:\n{json.dumps(data_chunk, ensure_ascii=False)}",
        config={"response_mime_type": "application/json"}
    )
    translated = json.loads(response.text)
    check_placeholders(data_chunk, translated)
    return translated

def main():
    src_path = Path("lang/no.json")
    dst_path = Path("lang/en.json")
    data = json.loads(src_path.read_text(encoding="utf-8"))

    out = {
        "_meta": {
            "language": "en",
            "note": "English localization for Mimir OS"
        }
    }

    # Oversett mindre seksjoner direkte
    for section in ["ui", "verb_groups", "recipes", "spells", "lore_books", "jira_tickets", "monsters"]:
        print(f"Translating '{section}'...")
        out[section] = translate_chunk(data[section])

    # Oversett store seksjoner i mindre bolker på 15 oppføringer om gangen
    for big_section in ["items", "rooms", "npcs"]:
        out[big_section] = {}
        keys = list(data[big_section].keys())
        for i in range(0, len(keys), 15):
            batch_keys = keys[i:i+15]
            print(f"Translating '{big_section}' ({i+1}..{i+len(batch_keys)}/{len(keys)})...")
            batch = {k: data[big_section][k] for k in batch_keys}
            out[big_section].update(translate_chunk(batch))

    # Oversett mimir i tre deler
    out["mimir"] = {
        "lines": translate_chunk(data["mimir"]["lines"]),
        "moods": translate_chunk(data["mimir"]["moods"]),
        "hints": translate_chunk(data["mimir"]["hints"]),
    }

    dst_path.write_text(json.dumps(out, indent=2, ensure_ascii=False), encoding="utf-8")
    print("Done! Saved to lang/en.json")

if __name__ == "__main__":
    main()
