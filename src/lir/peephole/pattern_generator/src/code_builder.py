class CodeBuilder:
    def __init__(self, indent: str = "    ") -> None:
        self.lines: list[str] = []
        self.level = 0
        self.indent = indent

    def line(self, text: str = "") -> None:
        if text:
            self.lines.append(f"{self.indent * self.level}{text}")
        else:
            self.lines.append("")

    def extend_block(self, block: str) -> None:
        for line in block.splitlines():
            self.line(line)

    def open_block(self, header: str) -> None:
        self.line(f"{header} {{")
        self.level += 1

    def close_block(self, suffix: str = "") -> None:
        self.level -= 1
        if suffix:
            self.line(f"}} {suffix}")
        else:
            self.line("}")

    def render(self) -> str:
        return "\n".join(self.lines)
