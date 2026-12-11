import json


class GeneratorConfig:
    def __init__(self, path: str = "config.json") -> None:
        with open(path, encoding="utf-8") as config_file:
            self._info: dict = json.load(config_file)

        self.mapping: dict[str, list[str]] = self._info.get("mapping", {})
        self.reverse_mapping: dict[str, str] = {}
        for mnemonic, opcodes in self.mapping.items():
            for opcode in opcodes:
                self.reverse_mapping[opcode] = mnemonic

    def opcodes(self, mnemonic: str) -> list[str]:
        return self.mapping.get(mnemonic, [])

    def used_args(self, mnemonic: str) -> int:
        return int(self._info.get("used_args", {}).get(mnemonic, 0) or 0)

    def function(self, name: str) -> str:
        return self._info.get("functions", {}).get(name, "")

    def condition(self, name: str) -> str:
        return self._info.get("conditions", {}).get(name, "")

    def action(self, name: str) -> str:
        return self._info.get("actions", {}).get(name, "")

    def type_names(self, operand_type: str) -> list[str]:
        return self._info.get("types", {}).get(operand_type, [])

    def arg_names(self) -> list[str]:
        names = list(self._info.get("arg_names", []))
        fallback = ["farg", "sarg", "targ"]

        while len(names) < 3:
            names.append(fallback[len(names)])

        if len(names) >= 3 and names[1] == names[2] == "sarg":
            names[2] = "targ"

        return names

    def arg_name(self, index: int) -> str:
        names = self.arg_names()
        if index >= len(names):
            raise IndexError(
                f"Argument index {index} is out of bounds for arg_names"
            )
        return names[index]

    def instr_ptr(self, index: int) -> str:
        if index == 0:
            return "lh"

        next_function = self.function("next")
        return f"{next_function}(lh, bb->lmap.exit, {index})"
