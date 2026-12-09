import { useSyncExternalStore } from 'react'

/*
 * Site sound: one on/off setting for the Home music and the button clicks.
 * It is off by default and remembered in localStorage. Audio only starts
 * after the visitor interacts with the page, so nothing ever autoplays.
 */

const STORAGE_KEY = 'emi-portfolio-sound'
const MUSIC_SRC = '/audio/home-theme.mp3'
const MUSIC_VOLUME = 0.35
const CLICK_VOLUME = 0.12

const listeners = new Set<() => void>()
let enabled = readStoredSetting()

let context: AudioContext | null = null
let musicGain: GainNode | null = null
let musicSource: AudioBufferSourceNode | null = null
let musicBuffer: Promise<AudioBuffer> | null = null
let musicWanted = false

function readStoredSetting() {
  try {
    return window.localStorage.getItem(STORAGE_KEY) === 'on'
  } catch {
    return false
  }
}

function getContext() {
  if (!context) {
    const AudioContextClass =
      window.AudioContext ??
      (window as unknown as { webkitAudioContext?: typeof AudioContext })
        .webkitAudioContext
    if (!AudioContextClass) return null
    context = new AudioContextClass()
  }
  return context
}

function loadMusic(ctx: AudioContext) {
  musicBuffer ??= fetch(MUSIC_SRC)
    .then((response) => response.arrayBuffer())
    .then((data) => ctx.decodeAudioData(data))
  return musicBuffer
}

async function playMusicNow() {
  const ctx = getContext()
  if (!ctx || musicSource) return
  if (ctx.state === 'suspended') await ctx.resume().catch(() => undefined)
  // Browsers keep audio locked until the first click or tap.
  if (ctx.state !== 'running') return

  let buffer: AudioBuffer
  try {
    buffer = await loadMusic(ctx)
  } catch {
    musicBuffer = null
    return
  }
  if (!musicWanted || !enabled || musicSource) return

  const gain = ctx.createGain()
  gain.gain.setValueAtTime(0, ctx.currentTime)
  gain.gain.linearRampToValueAtTime(MUSIC_VOLUME, ctx.currentTime + 2)
  gain.connect(ctx.destination)

  const source = ctx.createBufferSource()
  source.buffer = buffer
  source.loop = true
  source.connect(gain)
  source.start()

  musicGain = gain
  musicSource = source
}

function fadeOutMusic() {
  const ctx = context
  const source = musicSource
  const gain = musicGain
  musicSource = null
  musicGain = null
  if (!ctx || !source || !gain) return

  gain.gain.cancelScheduledValues(ctx.currentTime)
  gain.gain.setValueAtTime(gain.gain.value, ctx.currentTime)
  gain.gain.linearRampToValueAtTime(0, ctx.currentTime + 0.6)
  source.stop(ctx.currentTime + 0.65)
}

function syncMusic() {
  if (musicWanted && enabled) void playMusicNow()
  else fadeOutMusic()
}

/** Ask for the Home music. It plays only while sound is on. */
export function requestMusic(wanted: boolean) {
  musicWanted = wanted
  syncMusic()
}

export function setSoundEnabled(next: boolean) {
  enabled = next
  try {
    window.localStorage.setItem(STORAGE_KEY, next ? 'on' : 'off')
  } catch {
    // Private browsing can block storage; the toggle still works for this visit.
  }
  listeners.forEach((listener) => listener())
  syncMusic()
}

export function useSoundEnabled() {
  return useSyncExternalStore(
    (listener) => {
      listeners.add(listener)
      return () => listeners.delete(listener)
    },
    () => enabled,
    () => false,
  )
}

/** A short, soft square-wave blip, synthesized on the spot. */
export function playClick() {
  if (!enabled) return
  const ctx = getContext()
  if (!ctx) return
  if (ctx.state === 'suspended') void ctx.resume()

  const now = ctx.currentTime
  const osc = ctx.createOscillator()
  const gain = ctx.createGain()
  osc.type = 'square'
  osc.frequency.setValueAtTime(880, now)
  osc.frequency.exponentialRampToValueAtTime(1320, now + 0.04)
  gain.gain.setValueAtTime(CLICK_VOLUME, now)
  gain.gain.exponentialRampToValueAtTime(0.0001, now + 0.09)
  osc.connect(gain)
  gain.connect(ctx.destination)
  osc.start(now)
  osc.stop(now + 0.1)
}

let clickListenerInstalled = false

/**
 * Plays the click for any button or link press, and unlocks audio on the
 * visitor's first interaction so remembered music can start.
 */
export function installClickSounds() {
  if (clickListenerInstalled) return
  clickListenerInstalled = true

  document.addEventListener(
    'pointerdown',
    (event) => {
      const target = event.target as Element | null
      if (target?.closest('button, a, [role="button"]')) playClick()
      syncMusic()
    },
    { capture: true },
  )
  document.addEventListener('keydown', (event) => {
    const target = event.target as Element | null
    if (
      (event.key === 'Enter' || event.key === ' ') &&
      target?.closest('button, a, [role="button"]')
    ) {
      playClick()
    }
    syncMusic()
  })
}
