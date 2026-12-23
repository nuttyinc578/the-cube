# Compile the spring palette and weather into CPE's portable add-on format.
# The same numeric recipes run in solo play and on the room host.
require "json"

class Spring
  def initialize
    @shapes = []
    @events = []
  end

  def crystal(name, sides, radius, color, density)
    # Match mass to polygon area, relative to CPE's bounding square.
    area_factor = sides.zero? ? Math::PI / 4 : sides * Math.sin(2 * Math::PI / sides) / 8
    @shapes << { name: name, kind: sides.zero? ? "circle" : "polygon",
                 sides: sides, size: radius, weight: (density * area_factor).round(3),
                 color: [16, 8, 0].map { |shift| (color >> shift) & 255 } }
  end

  def breeze(name, seconds, speed, lift, seeds)
    @events << { name: name, duration: seconds, wind: (speed * 40).round,
                 gravity_scale: (1.0 - lift).round(2), spawn_count: seeds }
  end

  def write(destination)
    data = { name: "Crystal Orchard", shapes: @shapes, events: @events }
    File.binwrite(destination, JSON.pretty_generate(data))
  end
end

pack = Spring.new
pack.crystal("Rose quartz", 6, 26, 0xf579a3, 1.8)
pack.crystal("Mint kite", 3, 32, 0x32ba96, 1.2)
pack.crystal("Honey drop", 0, 21, 0xf3ac36, 2.0)
pack.breeze("Petal drift", 6, 4.5, 0.85, 8)
pack.breeze("Rising bloom", 4, -2, 1.35, 6)
pack.write(ARGV.fetch(0))
