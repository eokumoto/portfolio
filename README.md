# Emi Okumoto's Portfolio

My personal portfolio site, styled like a cozy pixel-art game. It has my projects, a bit about me, and my resume.

**Live site: [emi-okumoto.vercel.app](https://emi-okumoto.vercel.app/)**

## Built with

- React and TypeScript
- Vite
- React Router
- Plain CSS, with shared colors, fonts and spacing in `src/styles/tokens.css`

## Pages

| Path | Page |
| --- | --- |
| `/` | Home, laid out like a title screen |
| `/projects` | Select Project |
| `/projects/:slug` | A page for each project |
| `/about` | About |
| `/resume` | Resume |

Sound is off by default. The button in the bottom-left corner of Home turns on the music and click sounds.

## Run it locally

You need Node.js 22.13 or newer.

```bash
git clone https://github.com/eokumoto/portfolio.git
cd portfolio
npm install
npm run dev
```

Other commands:

```bash
npm run build      # type-check and build into dist/
npm run preview    # serve the built site
npm run lint       # run ESLint
```

## Where things are

```text
src/data/         Text for the site: projects, about, resume, links
src/pages/        One component per page
src/components/   Shared pieces like buttons, panels and the image carousel
src/styles/       Design tokens and shared styles
public/images/    Backgrounds, thumbnails and screenshots
scripts/          The Python script that generates the Home music
```

To add a project, add an entry to `src/data/projects.ts` and put its images in `public/images/projects/`.
