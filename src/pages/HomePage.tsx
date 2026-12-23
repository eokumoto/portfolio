import { useEffect, useState } from 'react'
import { requestMusic } from '../audio/sound'
import { PixelButton } from '../components/PixelButton/PixelButton'
import { SocialLinks } from '../components/SocialLinks/SocialLinks'
import { SoundToggle } from '../components/SoundToggle/SoundToggle'
import { siteContent, splashTexts } from '../data/site'
import './HomePage.css'

export function HomePage() {
  const [splash] = useState(
    () => splashTexts[Math.floor(Math.random() * splashTexts.length)],
  )

  // The Home music plays only on this page, and only while sound is on.
  useEffect(() => {
    requestMusic(true)
    return () => requestMusic(false)
  }, [])

  // Browsers that tint their bars from the theme color get Home's blue sky here
  // and go back to the purple of the other pages on the way out.
  useEffect(() => {
    const themeColor = document.querySelector<HTMLMetaElement>('meta[name="theme-color"]')
    if (!themeColor) return
    const previous = themeColor.content
    themeColor.content = getComputedStyle(document.documentElement)
      .getPropertyValue('--home-sky')
      .trim()
    return () => {
      themeColor.content = previous
    }
  }, [])

  return (
    <main className="home-page">
      <div className="home-page__layout">
        <div className="home-page__main">
          <header className="home-page__title">
            <img
              alt={siteContent.homeLogo.alt}
              className="home-page__logo"
              height={siteContent.homeLogo.height}
              src={siteContent.homeLogo.src}
              width={siteContent.homeLogo.width}
            />
            {splash && (
              <p className="home-page__splash" aria-hidden="true">
                <span className="home-page__splash-text">{splash}</span>
              </p>
            )}
          </header>

          <nav className="home-page__navigation" aria-label="Portfolio">
            <div className="home-page__menu-buttons">
              {siteContent.primaryNavigation.map((item) => (
                <PixelButton
                  className="home-page__primary-button"
                  key={item.to}
                  to={item.to}
                >
                  {item.label}
                </PixelButton>
              ))}
            </div>
            <SocialLinks compact />
          </nav>
        </div>
      </div>

      <div className="home-page__corner home-page__corner--left">
        <SoundToggle />
        <p className="home-page__fine-print">{siteContent.versionLabel}</p>
      </div>

      <footer className="home-page__corner home-page__corner--right">
        <p className="home-page__fine-print">
          <span className="home-page__copyright-mark">©</span>{' '}
          {new Date().getFullYear()} {siteContent.copyrightHolder}
        </p>
      </footer>
    </main>
  )
}
