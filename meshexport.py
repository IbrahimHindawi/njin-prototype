import hou

def main():
    node = hou.selectedNodes()[0]
    geo = node.geometry()
    prims = geo.prims()
    points = geo.points()

    indices_str = ''
    indices_count = 0
    for prim in prims:
        indices_str += f'\t{str(prim.points()[0].number())}, {str(prim.points()[1].number())}, {str(prim.points()[2].number())},\n'
        indices_count += 3
        # print(indices_str)

    vertices_str = ''
    vertices_count = 0
    for point in points:
        x = str(point.position()[0]) + 'f'
        y = str(point.position()[1]) + 'f'
        z = str(point.position()[2]) + 'f'
        s = str(point.attribValue('uv')[0]) + 'f'
        t = str(point.attribValue('uv')[1]) + 'f'
        u = str(point.attribValue('uv')[2]) + 'f'
        n = str(point.attribValue('N')[0]) + 'f'
        m = str(point.attribValue('N')[1]) + 'f'
        o = str(point.attribValue('N')[2]) + 'f'
        vertices_count += 9
        vertices_str += f'\t{x},{y},{z},{s},{t},{u},{n},{m},{o},\n'
        # print(vertices_str)
    node = hou.node('.')
    filepath = node.parm('filepath').eval()
    asset_name = filepath.split('/')[-1]
    # c
    header = '#include "core.h"\n'
    indices_str = f'u32 {asset_name}_indices[{indices_count}] = {{\n{indices_str}}};\n\n'
    vertices_str = f'f32 {asset_name}_vertices[{vertices_count}] = {{\n{vertices_str}}};\n\n'
    header += indices_str + vertices_str
    with open(filepath + '.c', 'w') as f:
        f.write(header)
    # h
    header = '#include "core.h"\n'
    indices_str = f'extern const u32 {asset_name}_indices[{indices_count}];\n\n'
    vertices_str = f'extern const f32 {asset_name}_vertices[{vertices_count}];\n\n'
    header += indices_str + vertices_str
    with open(filepath + '.h', 'w') as f:
        f.write(header)
