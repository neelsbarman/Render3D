interface Props {
  label: string
  value: string
  note?: string
}

export default function StatTile({ label, value, note }: Props) {
  return (
    <div className="stat-tile">
      <span className="stat-label">{label}</span>
      <span className="stat-value">{value}</span>
      {note && <span className="muted">{note}</span>}
    </div>
  )
}
