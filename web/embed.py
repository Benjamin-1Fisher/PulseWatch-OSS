from pathlib import Path
import sys

data = Path(sys.argv[1]).read_bytes()
rows = [",".join(map(str, data[i:i+24])) for i in range(0, len(data), 24)]
Path(sys.argv[2]).write_text("static const unsigned char page[] = {\n" +
                             ",\n".join(rows) + ",0};\n", encoding="ascii")
