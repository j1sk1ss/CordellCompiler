import json
import re
from typing import Optional

from src.brackets import BracketParser
from src.pattern import Instruction, Operand, OperandType, Pattern


class PTRNParser:
    def __init__(self, config: str = "config.json") -> None:
        with open(config, encoding="utf-8") as config_file:
            self.parse_info: dict = json.load(config_file)
        self.brackets = BracketParser()

    def _parse_operand(self, text: str) -> Operand:
        text = text.strip()
        variable_match = re.match(r"^(\w+)_(\d+)$", text)
        if variable_match:
            type_part, var_name = variable_match.groups()
            try:
                operand_type = OperandType(type_part)
                return Operand(type=operand_type, var_name=var_name)
            except ValueError:
                pass

        parts = text.split()
        if len(parts) == 2:
            type_part, value = parts
            try:
                operand_type = OperandType(type_part)
                return Operand(type=operand_type, value=value)
            except ValueError:
                pass
        elif len(parts) == 1:
            try:
                operand_type = OperandType(text)
                return Operand(type=operand_type)
            except ValueError:
                pass

        const_match = re.match(r"^const\s+(.+)$", text)
        if const_match:
            return Operand(
                type=OperandType.CONST,
                value=const_match.group(1),
            )

        raise ValueError(f"Unknown operand: {text}")

    def _parse_instruction(self, line: str) -> Optional[Instruction]:
        line = line.split(";")[0].strip()
        if not line:
            return None

        parts = line.split(None, 1)
        mnemonic = parts[0].lower()
        used_args = self.parse_info.get("used_args", {})
        if mnemonic not in used_args:
            raise ValueError(f"Unknown mnemonic: {mnemonic}")

        operands: list[Optional[Operand]] = [
            None
        ] * int(used_args.get(mnemonic) or 0)

        if len(parts) == 1:
            return Instruction(mnemonic=mnemonic, operands=operands)

        _, operands_part = parts
        for operand_text in operands_part.split(","):
            operand_text = operand_text.strip()
            if not operand_text:
                continue
            operands.append(self._parse_operand(operand_text))

        return Instruction(mnemonic=mnemonic, operands=operands)

    @staticmethod
    def _safe_split(source: str, delimiter: str = "/") -> list[str]:
        buffer: list[str] = []
        parts: list[str] = []

        for line in source.splitlines(keepends=True):
            if line.lstrip().startswith(";"):
                continue

            segments = line.split(delimiter)
            buffer.append(segments[0])

            for segment in segments[1:]:
                parts.append("".join(buffer))
                buffer = [segment]

        tail = "".join(buffer).strip()
        if tail:
            parts.append(tail)

        return parts

    def _parse_match_instructions(
        self,
        text: str,
    ) -> list[Instruction]:
        instructions: list[Instruction] = []
        for line in text.strip().split("\n"):
            line = line.strip()
            cleaned, condition_items, bracket_type = self.brackets.extract(
                line
            )
            instruction = self._parse_instruction(cleaned)
            if instruction:
                instructions.append(instruction)
            if instruction and bracket_type == "if":
                self.brackets.apply(condition_items, instruction, False)
        return instructions

    def _parse_replace_instructions(
        self,
        text: str,
    ) -> list[Instruction]:
        instructions: list[Instruction] = []
        for line in text.strip().split("\n"):
            line = line.strip()
            if not line:
                continue

            cleaned, action_items, bracket_type = self.brackets.extract(line)
            if cleaned == "delete":
                instructions.append(
                    Instruction(mnemonic="delete", operands=[])
                )
                continue

            instruction = self._parse_instruction(cleaned)
            if instruction and bracket_type == "do":
                self.brackets.apply(action_items, instruction, True)
            if instruction:
                instructions.append(instruction)

        return instructions

    def parse_patterns(self, source: str) -> list[Pattern]:
        """Parse the PTRN source into a list of patterns."""
        patterns: list[Pattern] = []
        pattern_texts = self._safe_split(source.strip(), "/")

        for pattern_text in pattern_texts:
            pattern_text = pattern_text.strip()
            if not pattern_text:
                continue

            if "->" not in pattern_text:
                raise ValueError(
                    f"Pattern without '->': {pattern_text[:50]}..."
                )

            left, right = pattern_text.split("->", 1)
            match = self._parse_match_instructions(left)
            if not match:
                raise ValueError("Empty pattern")

            replace = self._parse_replace_instructions(right)
            patterns.append(Pattern(match=match, replace=replace))

        return patterns
