import re

from src.pattern import Instruction


class BracketParser:
    PATTERN = re.compile(r"\[(if|do):([^\]]+)\]\s*$")

    def extract(self, line: str) -> tuple[str, list[dict], str]:
        cleaned = line.split(";")[0].strip()
        match = self.PATTERN.search(cleaned)
        if not match:
            return cleaned, [], ""

        bracket_type = match.group(1)
        content = match.group(2).strip()
        cleaned = cleaned[: match.start()].rstrip()

        items: list[dict] = []
        for item in content.split(","):
            item = item.strip()
            if ":" in item:
                target, value = item.split(":", 1)
                items.append(
                    {
                        "type": bracket_type,
                        "target": target.strip(),
                        "value": value.strip(),
                    }
                )
            else:
                items.append(
                    {
                        "type": bracket_type,
                        "target": None,
                        "value": item,
                    }
                )

        return cleaned, items, bracket_type

    def apply(
        self,
        items: list[dict],
        instruction: Instruction,
        is_action: bool,
    ) -> None:
        for item in items:
            target = item.get("target")
            indices = self._target_indices(target, instruction)
            for index in indices:
                operand = instruction.operands[index]
                if not operand:
                    continue
                if is_action:
                    operand.actions.append({"value": item.get("value")})
                else:
                    operand.conditions.append({"value": item.get("value")})

    @staticmethod
    def _target_indices(
        target: str | None,
        instruction: Instruction,
    ) -> list[int]:
        if not target:
            return list(range(len(instruction.operands)))

        for index, operand in enumerate(instruction.operands):
            if not operand:
                continue
            if operand.var_name == target or f"arg{index + 1}" == target:
                return [index]

        raise ValueError(f"Unknown target in condition: {target}")
