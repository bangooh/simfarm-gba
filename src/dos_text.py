"""Read short notices from the authenticated English installation at build time."""

import hashlib
import json


def c_string(data, start):
    return data[start:data.index(b"\0", start)].decode("ascii")


def evaluation_titles(exe):
    # Five consecutive ASCIIZ captions, rendered with the original letter case.
    return [s.decode("ascii") for s in exe[0x88AF6:].split(b"\0", 5)[:5]]


def notices(exe, files):
    """Keep the R104 line breaks and split points for variable-length fields."""
    result = {}

    def rows(prefix, start, widths):
        remaining = c_string(exe, start).upper()
        for i, width in enumerate(widths, 1):
            if remaining[width:width+1] != " ":
                raise ValueError(f"Unexpected word break in {prefix} at line {i}")
            result[prefix + str(i)] = remaining[:width]
            remaining = remaining[width+1:]
        result[prefix + str(len(widths)+1)] = remaining

    rows("HOME_UP_", 0x88CC4, [18, 18, 18, 17])
    rows("HOME_DOWN_", 0x88C5A, [20, 17, 21])
    rows("HARVEST_", 0x8A832, [21])
    rows("RODEO_WON_", 0x86791, [21])
    rows("RODEO_LOST_", 0x867BF, [21])
    rows("FAIR_WON_", 0x867F0, [19])
    rows("FAIR_LOST_", 0x8681C, [6])
    for i, start in enumerate([0x869AC, 0x869B3, 0x869BA, 0x869C1]):
        result[f"FAIR_NAME_{i}"] = c_string(exe, start).upper()

    result["NEW_GAME"] = c_string(exe, 0x88634).upper()
    result["FAIR_TITLE"] = c_string(exe, 0x866AA).upper()
    # The DOS prompt uses three string fields and one numeric entry fee.
    intro, article, preposition, end = c_string(exe, 0x866C5).split("%s")
    result["FAIR_ENTER"] = intro[len(result["FAIR_TITLE"]):].strip().upper()
    result["FAIR_ARTICLE"] = article.upper()
    result["FAIR_IN"] = preposition.rstrip().upper()
    judging, fee = end.split("? ")
    result["FAIR_JUDGE"] = judging.upper() + "?"
    result["FAIR_FEE"] = (fee % 200).upper()

    for key, file, offset, length in [
        ("TAX_ESTIMATE", "events.dat", 0x2140, 15),
        ("FUNDS_LOW", "qmessage.dat", 0, 16),
        ("CROPS_TITLE", "card10.hc", 0x27, 16),
        ("LIVESTOCK_TITLE", "card5.hc", 0x27, 21),
        ("FIELD_INDEX", "card2.hc", 0x10, 16),
        ("NUTRIENTS_LOW", "card2.hc", 0xFE, 18),
        ("WATER_HIGH", "card2.hc", 0x118, 14),
        ("TOXICITY_HIGH", "card2.hc", 0x156, 18),
    ]:
        result[key] = files[file][offset:offset+length].decode("ascii").upper()
    empty = files["events.dat"][:44].decode("ascii").replace("@", "")
    empty = " ".join(empty.upper().split())
    result["EMPTY_1"], result["EMPTY_2"] = empty[:17], empty[18:]
    return result


def write_notices(out, exe, files):
    labels = notices(exe, files)
    # Verify the extracted values independently of the window layout tests.
    payload = json.dumps([labels, evaluation_titles(exe)], sort_keys=True).encode("ascii")
    if hashlib.sha256(payload).hexdigest() != "53bb41951d0563767efefad2de11ad9077b4fbd94e245fd1b3bbbf6e19263b25":
        raise ValueError("Unexpected DOS notice or caption data")
    for key, value in labels.items():
        print(f"#define DOS_{key} {json.dumps(value)}", file=out)


def examine_rows(data):
    """Decode the fixed DOS ITEMTEXT records used by the EXAMINE window."""
    import textwrap
    lines = data.decode('cp437').splitlines()
    result = []
    # Bridge follows the longer crop records. The eighth line is padding.
    for start in [*range(0, 704, 8), 1026]:
        parts = [s.rstrip('@ ').replace('`', '').upper() for s in lines[start:start+7]]
        # Some full-width titles put the ~~ delimiter on the next line.
        # Food Processor has only a blank separator, and Rocks has no padding.
        title = parts[0].rstrip('~ ')
        body = []
        for line in parts[1:]:
            if line.strip('~ ') or body:
                body.append(line)
        rows = [title]
        if body:
            rows.append('')
            paragraph = []
            for line in body + ['']:
                if not line or line.endswith('~'):
                    if line:
                        paragraph.append(line.rstrip('~'))
                    rows.extend(textwrap.wrap(' '.join(' '.join(paragraph).split()), 17))
                    paragraph = []
                    if not line:
                        rows.append('')
                else:
                    paragraph.append(line)
            while not rows[-1]:
                rows.pop()
        assert len(rows) <= 10 and all(len(s) <= 27 for s in rows), (start, rows)
        result.append(rows + [''] * (10-len(rows)))
    return result
