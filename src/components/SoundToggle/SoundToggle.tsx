import { setSoundEnabled, useSoundEnabled } from '../../audio/sound'
import './SoundToggle.css'

interface SoundToggleProps {
  className?: string
}

export function SoundToggle({ className = '' }: SoundToggleProps) {
  const enabled = useSoundEnabled()

  return (
    <button
      aria-label="Music and sound effects"
      aria-pressed={enabled}
      className={['sound-toggle', className].filter(Boolean).join(' ')}
      onClick={() => setSoundEnabled(!enabled)}
      type="button"
    >
      <span aria-hidden="true" className="sound-toggle__icon">
        ♪
      </span>
      <span aria-hidden="true">Music: {enabled ? 'On' : 'Off'}</span>
    </button>
  )
}
