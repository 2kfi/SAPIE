import { useCallback, useEffect, useState } from 'react'
import Login from './screens/Login'
import Register from './screens/Register'
import Shell from './screens/Shell'
import Store from './screens/Store'
import PlainHttpNotice from './components/PlainHttpNotice'
import {
  logout,
  SESSION_EXPIRED_MESSAGE,
  setUnauthorizedHandler,
  type Session,
} from './api'
import { navigate, readRoute, type Route } from './routes'

export default function App() {
  const [route, setRoute] = useState<Route>(() => readRoute())
  const [session, setSession] = useState<Session | null>(null)
  const [authReason, setAuthReason] = useState<string | null>(null)
  const [notice, setNotice] = useState('')

  useEffect(() => {
    const onHashChange = () => setRoute(readRoute())
    window.addEventListener('hashchange', onHashChange)
    return () => window.removeEventListener('hashchange', onHashChange)
  }, [])

  useEffect(() => {
    setUnauthorizedHandler(() => {
      setSession(null)
      setAuthReason(SESSION_EXPIRED_MESSAGE)
      navigate('login')
      setRoute('login')
    })
    return () => setUnauthorizedHandler(null)
  }, [])

  const go = useCallback((next: Route) => {
    setRoute(next)
    navigate(next)
  }, [])

  const connected = useCallback((nextSession: Session) => {
    setSession(nextSession)
    setAuthReason(null)
    setNotice('')
    go('friends')
  }, [go])

  const signOut = useCallback(() => {
    const active = session
    setSession(null)
    setAuthReason(null)
    setNotice('You have signed out.')
    go('store')
    if (active) void logout(active.server, active.token).catch(() => undefined)
  }, [go, session])

  const requiresSession = route === 'friends' || route === 'account' || route === 'live'

  return (
    <>
      <PlainHttpNotice />
      {route === 'login' || (requiresSession && !session) ? (
        <Login
          onConnected={connected}
          onNavigate={go}
          reason={authReason ?? (requiresSession ? 'Sign in to use your SAPIE account.' : null)}
        />
      ) : route === 'register' ? (
        <Register onConnected={connected} onBack={() => go('login')} />
      ) : route === 'store' ? (
        <>
          {notice ? <p className="app-notice" role="status">{notice}</p> : null}
          <Store onNavigate={go} session={session} onSignOut={signOut} />
        </>
      ) : session ? (
        <Shell
          route={route}
          session={session}
          onNavigate={go}
          onNotice={setNotice}
          onSignOut={signOut}
        />
      ) : (
        <Login onConnected={connected} onNavigate={go} />
      )}
    </>
  )
}
