export interface SocialLink {
  href: string
  id: 'email' | 'github' | 'linkedin'
  label: string
}

export interface Education {
  degree: string
  expectedGraduation: string
  majorGpa?: string
  minor?: string
  university: string
}

export const siteContent = {
  name: 'Emi Okumoto',
  copyrightHolder: 'Emi Okumoto',
  versionLabel: 'Portfolio v1.0',
  subtitle: '3rd Year Software Engineering Student at Cal Poly San Luis Obispo',
  homeLogo: {
    alt: 'Emi Okumoto — Software Engineering Student — Build, Code, Create!',
    height: 724,
    src: '/images/emi-logo.png',
    width: 2172,
  },
  primaryNavigation: [
    { label: 'Projects', to: '/projects' },
    { label: 'About', to: '/about' },
    { label: 'Resume', to: '/resume' },
  ],
} as const

/**
 * Rotating blurbs by the Home title. One is picked at random on each visit.
 * Placeholders for now: Emi is sending the real list.
 */
export const splashTexts: readonly string[] = [
  'Build • Code • Create!',
  'Now on the App Store!',
  'Press start!',
  '100% pink!',
  'Works on my machine!',
]

export const education: Education = {
  degree: 'B.S. Software Engineering',
  expectedGraduation: 'May 2028',
  majorGpa: '3.65',
  minor: 'Minor in Mathematics',
  university: 'Cal Poly San Luis Obispo',
}

export const portfolioLinks = {
  github: {
    href: 'https://github.com/eokumoto',
    id: 'github',
    label: 'GitHub',
  },
  linkedin: {
    href: 'https://www.linkedin.com/in/emiokumoto/',
    id: 'linkedin',
    label: 'LinkedIn',
  },
  email: {
    href: 'mailto:eokumoto@calpoly.edu',
    id: 'email',
    label: 'Email',
  },
} satisfies Record<SocialLink['id'], SocialLink>

export const socialLinks: SocialLink[] = [
  portfolioLinks.github,
  portfolioLinks.linkedin,
  portfolioLinks.email,
]
