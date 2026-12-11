class OrderedSet:
    """Insertion-ordered set used for generated C conditions."""

    def __init__(self) -> None:
        self._items: list[str] = []
        self._seen: set[str] = set()

    def add(self, item: str) -> None:
        if item not in self._seen:
            self._seen.add(item)
            self._items.append(item)

    def __iter__(self):
        return iter(self._items)

    def __len__(self) -> int:
        return len(self._items)

    def __bool__(self) -> bool:
        return bool(self._items)


def join_conditions(conditions: OrderedSet) -> str:
    return " &&\n".join(conditions) if conditions else "1"
