const { DEFAULT_CENTRES, DEFAULT_REQUESTS, findBestCentre } = require('./_data');

module.exports = (req, res) => {
  res.setHeader('Content-Type', 'application/json');
  if (req.method === 'GET') {
    return res.status(200).json(DEFAULT_REQUESTS);
  }
  if (req.method === 'POST') {
    const body = typeof req.body === 'string' ? JSON.parse(req.body || '{}') : (req.body || {});
    const pool = Array.isArray(body.centres) && body.centres.length ? body.centres : DEFAULT_CENTRES;
    const match = findBestCentre(pool, body.city, body.category);
    if (!match.centre) {
      return res.status(400).json({ error: 'No active centres available' });
    }
    const rand = Math.floor(1000 + Math.random() * 9000);
    const created = {
      id: `EW-261214-${rand}`,
      owner: String(body.owner || 'Guest').trim(),
      category: String(body.category || 'Laptop'),
      model: String(body.model || 'Unknown Device').trim(),
      condition: String(body.condition || 'Working'),
      city: String(body.city || match.centre.city),
      centreId: match.centre.id,
      centreName: match.centre.name,
      score: match.score,
      status: 'Waiting',
      createdAt: new Date().toISOString().slice(0, 16).replace('T', ' ')
    };
    return res.status(201).json(created);
  }
  return res.status(405).json({ error: 'Method not allowed' });
};
