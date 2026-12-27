import type { ReactNode } from 'react'

interface Props {
  title: string
  description?: string
  /** Controls next to the title. */
  actions?: ReactNode
  children: ReactNode
}

export default function Panel({ title, description, actions, children }: Props) {
  return (
    <section className="panel">
      <header className="panel-header">
        <div>
          <h2>{title}</h2>
          {description && <p className="muted">{description}</p>}
        </div>
        {actions}
      </header>
      {children}
    </section>
  )
}
