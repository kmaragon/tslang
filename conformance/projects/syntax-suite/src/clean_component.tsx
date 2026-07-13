export function Chip({ label, onPick = () => {} }: { label: string; onPick?: () => void }) {
  const title = label.length > 8 ? <b>{label}</b> : label;
  return (
    <>
      <span className="chip" onClick={onPick}>{title}</span>
      {label && <em {...{ role: "note" }}>{label}</em>}
    </>
  );
}
