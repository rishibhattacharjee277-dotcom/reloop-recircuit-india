const { DEFAULT_CENTRES } = require('./_data');

module.exports = (req, res) => {
  res.setHeader('Content-Type', 'application/json');
  if (req.method === 'GET') {
    return res.status(200).json(DEFAULT_CENTRES);
  }
  if (req.method === 'POST') {
    const body = typeof req.body === 'string' ? JSON.parse(req.body || '{}') : (req.body || {});
    if (!body.name || !body.city) {
      return res.status(400).json({ error: 'Name and city are required' });
    }
    const categories = Array.isArray(body.categories)
      ? body.categories
      : String(body.categories || 'Laptop, Smartphone').split(',').map(s => s.trim()).filter(Boolean);
    const created = {
      id: 'c' + Date.now(),
      name: String(body.name).trim(),
      city: String(body.city).trim(),
      categories,
      capacity: Number(body.capacity) || 40,
      slaHours: Number(body.slaHours) || 24,
      rating: Math.min(5, Math.max(1, Number(body.rating) || 4.7)),
      active: true
    };
    return res.status(201).json(created);
  }
  return res.status(405).json({ error: 'Method not allowed' });
};
