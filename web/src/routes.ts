export type Route = 'store' | 'login' | 'register' | 'friends' | 'account' | 'live'

const routes: Route[] = ['store', 'login', 'register', 'friends', 'account', 'live']

export function readRoute(): Route {
  const hash = window.location.hash
  if (!hash) return 'store'
  const path = hash.replace(/^#\/?/, '').split('?')[0]
  return routes.find((route) => route === path) ?? 'store'
}

export function navigate(route: Route): void {
  window.location.hash = `#/${route}`
}
