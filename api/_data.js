const DEFAULT_CENTRES = [
  { id: 'c1', name: 'EcoCycle Okhla Hub', city: 'Delhi', categories: ['Laptop', 'Smartphone', 'Server/IT', 'Battery'], capacity: 85, slaHours: 24, rating: 4.8, active: true },
  { id: 'c2', name: 'Sahyadri E-Waste Works', city: 'Mumbai', categories: ['Laptop', 'Smartphone', 'Appliance'], capacity: 70, slaHours: 24, rating: 4.7, active: true },
  { id: 'c3', name: 'Silicon Valley GreenNode', city: 'Bengaluru', categories: ['Laptop', 'Server/IT', 'Smartphone', 'Battery'], capacity: 110, slaHours: 24, rating: 4.9, active: true },
  { id: 'c4', name: 'Coromandel Recircuit', city: 'Chennai', categories: ['Appliance', 'Laptop', 'Battery'], capacity: 60, slaHours: 48, rating: 4.6, active: true },
  { id: 'c5', name: 'Deccan Reclaim Lab', city: 'Hyderabad', categories: ['Server/IT', 'Laptop', 'Smartphone'], capacity: 90, slaHours: 24, rating: 4.8, active: true },
  { id: 'c6', name: 'Hooghly CleanTech Depot', city: 'Kolkata', categories: ['Laptop', 'Smartphone', 'Appliance', 'Battery'], capacity: 55, slaHours: 48, rating: 4.5, active: true },
  { id: 'c7', name: 'Mula-Mutha Circuit Care', city: 'Pune', categories: ['Laptop', 'Smartphone', 'Server/IT'], capacity: 75, slaHours: 24, rating: 4.7, active: true },
  { id: 'c8', name: 'Sabarmati GreenLoop', city: 'Ahmedabad', categories: ['Appliance', 'Battery', 'Smartphone'], capacity: 50, slaHours: 48, rating: 4.4, active: true },
  { id: 'c9', name: 'PinkCity E-Recovery', city: 'Jaipur', categories: ['Smartphone', 'Laptop', 'Appliance'], capacity: 45, slaHours: 72, rating: 4.5, active: true },
  { id: 'c10', name: 'Malabar Coastal Recycle', city: 'Kochi', categories: ['Laptop', 'Smartphone', 'Battery', 'Appliance'], capacity: 65, slaHours: 48, rating: 4.6, active: true }
];

const DEFAULT_REQUESTS = [
  { id: 'EW-261214-1042', owner: 'Ananya Verma', category: 'Laptop', model: 'Dell XPS 13', condition: 'Working', city: 'Delhi', centreId: 'c1', centreName: 'EcoCycle Okhla Hub', score: 96, status: 'Waiting', createdAt: '2026-12-14 10:15' },
  { id: 'EW-261214-2088', owner: 'Rohan Nair', category: 'Server/IT', model: 'HP ProLiant DL360', condition: 'Damaged', city: 'Bengaluru', centreId: 'c3', centreName: 'Silicon Valley GreenNode', score: 98, status: 'In Transit', createdAt: '2026-12-14 11:30' },
  { id: 'EW-261214-3190', owner: 'Meera Iyer', category: 'Smartphone', model: 'Pixel 7a', condition: 'Dead', city: 'Mumbai', centreId: 'c2', centreName: 'Sahyadri E-Waste Works', score: 93, status: 'Completed', createdAt: '2026-12-14 14:05' },
  { id: 'EW-261214-4512', owner: 'Kabir Das', category: 'Battery', model: 'UPS 12V Pack', condition: 'Dead', city: 'Kolkata', centreId: 'c6', centreName: 'Hooghly CleanTech Depot', score: 88, status: 'Waiting', createdAt: '2026-12-14 16:40' }
];

function scoreCentre(centre, city, category) {
  if (!centre.active) return -1;
  const cityPts = centre.city.toLowerCase() === String(city || '').toLowerCase() ? 40 : 10;
  const catPts = centre.categories.includes(category) ? 25 : 0;
  const capPts = Math.min(15, Math.round((centre.capacity / 100) * 15));
  const slaPts = centre.slaHours <= 24 ? 10 : centre.slaHours <= 48 ? 7 : 4;
  const ratingPts = Math.round((centre.rating / 5) * 10);
  return cityPts + catPts + capPts + slaPts + ratingPts;
}

function findBestCentre(centres, city, category) {
  let best = null;
  let bestScore = -1;
  for (const c of centres) {
    const s = scoreCentre(c, city, category);
    if (s > bestScore) {
      bestScore = s;
      best = c;
    }
  }
  return { centre: best, score: bestScore };
}

module.exports = { DEFAULT_CENTRES, DEFAULT_REQUESTS, scoreCentre, findBestCentre };
