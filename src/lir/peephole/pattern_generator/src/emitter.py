from collections import defaultdict

from src.code_builder import CodeBuilder
from src.config import GeneratorConfig
from src.enums import CaseGuard
from src.factories import GuardFactory


class GuardEmitter:
    @staticmethod
    def emit(builder: CodeBuilder, guard: CaseGuard) -> None:
        if guard is not CaseGuard.MOVE_WIDTH:
            return

        builder.line("if (")
        builder.level += 1
        builder.line("lh->farg && lh->sarg &&")
        builder.line(
            "lh->farg->t == LIR_REGISTER && "
            "lh->sarg->t == LIR_REGISTER &&"
        )
        builder.line("lh->farg->size != lh->sarg->size")
        builder.level -= 1
        builder.line(") break;")


class CodeEmitter:
    def __init__(self, config: GeneratorConfig) -> None:
        self.config = config

    def _emit_read_helper(self, builder: CodeBuilder) -> None:
        builder.open_block(
            "static int _peephole_subject_is_read("
            "lir_block_t* lh, lir_subject_t* subj)"
        )
        builder.line("return LIR_is_readop(lh->op) && (")
        builder.level += 1
        builder.line("LIR_subj_equals(lh->farg, subj) ||")
        builder.line("LIR_subj_equals(lh->sarg, subj) ||")
        builder.line("LIR_subj_equals(lh->targ, subj)")
        builder.level -= 1
        builder.line(");")
        builder.close_block()
        builder.line()

    def _emit_overwritten_helper(self, builder: CodeBuilder) -> None:
        builder.open_block(
            "static int _peephole_subject_is_overwritten("
            "lir_block_t* lh, lir_subject_t* subj)"
        )
        builder.line("return LIR_is_movop(lh->op) &&")
        builder.level += 1
        builder.line("LIR_subj_equals(lh->farg, subj) &&")
        builder.line("!LIR_subj_equals(lh->sarg, subj) &&")
        builder.line("!LIR_subj_equals(lh->targ, subj);")
        builder.level -= 1
        builder.close_block()
        builder.line()

    def _emit_dead_after_helpers(self, builder: CodeBuilder) -> None:
        builder.open_block(
            "static int _peephole_subject_dead_after_rec("
            "long pred, cfg_block_t* bb, lir_subject_t* subj, "
            "lir_block_t* start, unsigned long long counter)"
        )
        builder.line("if (!bb) return 1;")
        builder.open_block("if (bb->visited != counter)")
        builder.line("set_free(&bb->visitors);")
        builder.line("set_init(&bb->visitors, SET_NO_CMP);")
        builder.close_block()
        builder.line()
        builder.line("if (set_has(&bb->visitors, (void*)pred)) return 1;")
        builder.line("bb->visited = counter;")
        builder.line("set_add(&bb->visitors, (void*)pred);")
        builder.line()
        builder.line("lir_block_t* lh = start ? start : bb->lmap.entry;")
        builder.open_block("while (lh)")
        builder.open_block("if (!lh->unused)")
        builder.line("if (_peephole_subject_is_overwritten(lh, subj)) return 1;")
        builder.line("if (_peephole_subject_is_read(lh, subj)) return 0;")
        builder.close_block()
        builder.line("lh = LIR_get_next(lh, bb->lmap.exit, 1);")
        builder.close_block()
        builder.line()
        builder.open_block("set_foreach (cfg_block_t* succ, &bb->succ)")
        builder.line(
            "if (!_peephole_subject_dead_after_rec("
            "bb->id, succ, subj, NULL, counter)) return 0;"
        )
        builder.close_block()
        builder.line("return 1;")
        builder.close_block()
        builder.line()
        builder.open_block(
            "static int _peephole_subject_dead_after("
            "cfg_block_t* bb, lir_subject_t* subj, lir_block_t* start)"
        )
        builder.line("if (!subj) return 1;")
        builder.line(
            "unsigned long long counter = CFG_get_unique_counter();"
        )
        builder.line(
            "return _peephole_subject_dead_after_rec("
            "-1, bb, subj, start, counter);"
        )
        builder.close_block()
        builder.line()

    def _emit_preamble(self, builder: CodeBuilder) -> None:
        builder.line(
            "/* This is a generated code. "
            "Don't change it, use the main.py instead. */"
        )
        builder.line("#include <lir/peephole/peephole.h>")
        builder.line()
        self._emit_read_helper(builder)
        self._emit_overwritten_helper(builder)
        self._emit_dead_after_helpers(builder)

    def _emit_code_group(
        self,
        builder: CodeBuilder,
        codes: tuple[str, ...],
        opcodes: list[str],
    ) -> None:
        for opcode in sorted(opcodes):
            builder.line(f"case {opcode}:")

        builder.open_block("")
        for guard in GuardFactory.create(opcodes):
            GuardEmitter.emit(builder, guard)

        code_list = list(codes)
        if len(code_list) == 1:
            builder.extend_block(code_list[0])
        else:
            for index, code in enumerate(code_list):
                lines = code.splitlines()
                if not lines:
                    continue
                if index == 0:
                    for line in lines:
                        builder.line(line)
                else:
                    builder.line(f"else {lines[0]}")
                    for line in lines[1:]:
                        builder.line(line)

        builder.line("break;")
        builder.close_block()
        builder.line()

    def _emit_first_pass(
        self,
        builder: CodeBuilder,
        generated_code: dict[str, list[str]],
    ) -> None:
        builder.open_block(
            "int peephole_first_pass(cfg_block_t* bb)"
        )
        builder.line("int optimized = 0;")
        builder.line(
            "lir_block_t* lh = "
            "LIR_get_next(bb->lmap.entry, bb->lmap.exit, 0);"
        )
        builder.open_block("while (lh)")
        builder.open_block("if (!lh->unused) switch (lh->op)")

        grouped_cases: dict[tuple[str, ...], list[str]] = defaultdict(list)
        for opcode, codes in generated_code.items():
            normalized_codes = tuple(code.rstrip() for code in codes)
            grouped_cases[normalized_codes].append(opcode)

        for codes, opcodes in sorted(
            grouped_cases.items(),
            key=lambda item: sorted(item[1])[0],
        ):
            self._emit_code_group(builder, codes, opcodes)

        builder.line("default: break;")
        builder.close_block()
        builder.line("lh = LIR_get_next(lh, bb->lmap.exit, 1);")
        builder.close_block()
        builder.line("return optimized;")
        builder.close_block()

    def generate(self, generated_code: dict[str, list[str]]) -> str:
        builder = CodeBuilder()
        self._emit_preamble(builder)
        self._emit_first_pass(builder, generated_code)
        return builder.render()
