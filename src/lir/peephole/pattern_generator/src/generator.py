from src.action_helpers import ActionHelpers
from src.actions import ActionEmitter
from src.assignment import OperandAssigner
from src.conditions import PatternConditionEmitter
from src.config import GeneratorConfig
from src.emitter import CodeEmitter
from src.factories import TempNameFactory
from src.operands import OperandEmitter
from src.pattern import Pattern


class CodeGenerator:
    def __init__(
        self,
        patterns: list[Pattern],
        path: str = "config.json",
    ) -> None:
        self.patterns = patterns
        self.config = GeneratorConfig(path)
        self.operands = OperandEmitter(self.config)
        self.temps = TempNameFactory()
        self.conditions = PatternConditionEmitter(
            self.config,
            self.operands,
        )
        self.helpers = ActionHelpers(
            self.config,
            self.operands,
            self.temps,
        )
        self.assigner = OperandAssigner(self.helpers, self.temps)
        self.actions = ActionEmitter(
            self.config,
            self.operands,
            self.temps,
            self.helpers,
            self.assigner,
        )
        self.emitter = CodeEmitter(self.config)
        self.generated_code: dict[str, list[str]] = {}

    def _generate_single_pattern(
        self,
        pattern: Pattern,
    ) -> dict[str, list[str]]:
        result: dict[str, list[str]] = {}
        if not pattern.match:
            return result

        first_instruction = pattern.match[0]
        opcodes = self.config.opcodes(first_instruction.mnemonic)
        if not opcodes:
            print(
                "Warning: unknown mnemonic "
                f"{first_instruction.mnemonic}"
            )
            return result

        condition = self.conditions.pattern_condition(pattern)
        action = self.actions.generate_pattern_action(pattern)
        if not action:
            return result

        if condition == "1":
            code = "{\n"
        else:
            code = f"if ({condition}) {{\n"

        for line in action:
            code += f"    {line}\n"
        code += "}"

        for opcode in opcodes:
            result.setdefault(opcode, []).append(code)

        return result

    def generate(self) -> str:
        self.generated_code.clear()
        self.temps.reset()

        for pattern in self.patterns:
            pattern_code = self._generate_single_pattern(pattern)
            for opcode, codes in pattern_code.items():
                self.generated_code.setdefault(opcode, []).extend(codes)

        return self.emitter.generate(self.generated_code)
