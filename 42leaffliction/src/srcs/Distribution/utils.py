import matplotlib.pyplot as plt


def print_distribution(data):
    # Print repartition
    labels = list(data.keys())
    values = list(data.values())
    plt.figure(figsize=(15, 8))
    plt.pie(values, labels=labels, autopct='%1.1f%%', startangle=90)
    plt.title("Images per Class")
    plt.show()

    # Print quantity
    n = len(values)
    colors = plt.get_cmap('tab20', n).colors
    plt.figure(figsize=(15, 8))
    plt.bar(labels, values, color=colors)
    plt.title("Images per Class")
    plt.xlabel("Class")
    plt.ylabel("Images")
    plt.xticks(rotation=45, ha='right')
    plt.tight_layout()
    plt.show()
