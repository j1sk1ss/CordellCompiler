import sys
import traceback

from src.generator import CodeGenerator
from src.parser import PTRNParser


def _generate_from_ptrn(ptrn_source: str) -> str:
    parser = PTRNParser()
    patterns = parser.parse_patterns(source=ptrn_source)
    generator = CodeGenerator(patterns=patterns)
    return generator.generate()


def _read_source() -> str:
    if len(sys.argv) < 2:
        print("Usage: python3 main.py <pattern.ptrn>", file=sys.stderr)
        raise SystemExit(1)

    with open(sys.argv[1], encoding="utf-8") as source_file:
        return source_file.read()


def main() -> None:
    try:
        code = _generate_from_ptrn(_read_source())
        with open("peephole_generated.c", "w", encoding="utf-8") as output:
            output.write(code)
    except Exception as error:
        print(f"Error: {error}", file=sys.stderr)
        traceback.print_exc()
        raise SystemExit(1) from error


if __name__ == "__main__":
    main()
