import config from "./config.json" with { type: "json" };

declare global {
  interface Window { tscc: boolean; }
}

type Handler = ({ id, payload }: { id: number; payload: string },
                ...rest: unknown[]) => void;

const pick = <T,>(xs: T[]) => xs[0];
const first = pick<number>([1, 2, 3]);
const asserted = <string>JSON.parse("\"x\"");
const bound = pick<string>;

export function drain([head = null, ...tail]: (string | null)[],
                      { onEach }: { onEach?: Handler } = {}) {
  try {
    for (const [index, item] of tail.entries()) {
      if (item == null) continue;
      onEach?.({ id: index, payload: item });
    }
  } catch ({ message, stack }) {
    console.error(message ?? stack);
  } finally {
    void head;
  }
}
