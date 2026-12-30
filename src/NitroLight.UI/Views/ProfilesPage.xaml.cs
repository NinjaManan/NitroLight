using Microsoft.UI.Xaml;
using Microsoft.UI.Xaml.Controls;
using Microsoft.UI.Xaml.Media;
using NitroLight.UI.Models;
using NitroLight.UI.ViewModels;
using System;
using System.Linq;
using Windows.UI;

namespace NitroLight.UI.Views;

/// <summary>
/// Profiles page code-behind
/// </summary>
public sealed partial class ProfilesPage : Page
{
    public MainViewModel ViewModel => (MainViewModel?)DataContext;

    private Profile? _editingProfile;
    private bool _isNewProfile = false;

    public ProfilesPage()
    {
        InitializeComponent();
        Loaded += ProfilesPage_Loaded;
        DataContextChanged += ProfilesPage_DataContextChanged;
    }

    private void ProfilesPage_Loaded(object sender, RoutedEventArgs e)
    {
        // Select active profile in list
        if (ViewModel?.ActiveProfile != null)
        {
            ProfilesListView.SelectedItem = ViewModel.ActiveProfile;
            ProfilesListView.ScrollIntoView(ViewModel.ActiveProfile);
        }
    }

    private void ProfilesPage_DataContextChanged(FrameworkElement sender, DataContextChangedEventArgs args)
    {
        if (ViewModel != null)
        {
            ViewModel.PropertyChanged += ViewModel_PropertyChanged;
        }
    }

    private void ViewModel_PropertyChanged(object? sender, System.ComponentModel.PropertyChangedEventArgs e)
    {
        if (e.PropertyName == nameof(ViewModel.ActiveProfile))
        {
            ProfilesListView.SelectedItem = ViewModel.ActiveProfile;
            if (ViewModel.ActiveProfile != null)
                ProfilesListView.ScrollIntoView(ViewModel.ActiveProfile);
        }
    }

    private void NewProfileButton_Click(object sender, RoutedEventArgs e)
    {
        StartEditProfile(null);
    }

    private void ApplyProfile_Click(object sender, RoutedEventArgs e)
    {
        if (sender is Button btn && btn.Tag is string profileId)
        {
            var profile = ViewModel?.Profiles.FirstOrDefault(p => p.Id == profileId);
            if (profile != null)
            {
                ViewModel.ApplyProfileCommand.Execute(profile);
            }
        }
    }

    private void EditProfile_Click(object sender, RoutedEventArgs e)
    {
        if (sender is Button btn && btn.Tag is string profileId)
        {
            var profile = ViewModel?.Profiles.FirstOrDefault(p => p.Id == profileId);
            if (profile != null)
            {
                StartEditProfile(profile);
            }
        }
    }

    private void DuplicateProfile_Click(object sender, RoutedEventArgs e)
    {
        if (sender is Button btn && btn.Tag is string profileId)
        {
            var profile = ViewModel?.Profiles.FirstOrDefault(p => p.Id == profileId);
            if (profile != null)
            {
                ViewModel.DuplicateProfileCommand.Execute(profile);
            }
        }
    }

    private void DeleteProfile_Click(object sender, RoutedEventArgs e)
    {
        if (sender is Button btn && btn.Tag is string profileId)
        {
            var profile = ViewModel?.Profiles.FirstOrDefault(p => p.Id == profileId);
            if (profile != null)
            {
                ViewModel.DeleteProfileCommand.Execute(profile);
            }
        }
    }

    private void StartEditProfile(Profile? profile)
    {
        _editingProfile = profile;
        _isNewProfile = profile == null;

        EditorTitle.Text = _isNewProfile ? "Create New Profile" : "Edit Profile";
        ProfileNameTextBox.Text = profile?.Name ?? "";
        ProfileDescriptionTextBox.Text = profile?.Description ?? "";

        EditModeComboBox.SelectedItem = profile?.Mode ?? LightingMode.AmbientSync;
        EditAlgorithmComboBox.SelectedItem = profile?.Algorithm ?? ColorAlgorithm.DominantColor;
        EditMonitorComboBox.SelectedItem = ViewModel?.Monitors.FirstOrDefault(m => m.Id == profile?.MonitorId) ?? ViewModel?.Monitors.FirstOrDefault();

        EditIntensitySlider.Value = profile?.Intensity ?? 1.0;
        EditBrightnessSlider.Value = profile?.Brightness ?? 1.0;
        EditSaturationSlider.Value = profile?.Saturation ?? 1.0;
        EditTransitionSlider.Value = profile?.TransitionSpeed ?? 0.5;
        EditSmoothingSlider.Value = profile?.Smoothing ?? 0.7;
        EditCaptureFpsComboBox.SelectedItem = profile?.CaptureFps ?? 30;
        EditOutputFpsComboBox.SelectedItem = profile?.OutputFps ?? 60;

        EditDarkSuppressionSlider.Value = profile?.DarkSuppression ?? 0.1;
        EditHighlightSuppressionSlider.Value = profile?.HighlightSuppression ?? 0.9;
        EditSceneChangeSlider.Value = profile?.SceneChangeThreshold ?? 0.3;

        if (profile?.StaticColor != null)
        {
            EditStaticColorBrush.Color = profile.StaticColor.ToWindowsColor();
        }

        ProfileEditorBorder.Visibility = Visibility.Visible;
        ProfileNameTextBox.Focus(FocusState.Programmatic);
    }

    private void CancelEdit_Click(object sender, RoutedEventArgs e)
    {
        ProfileEditorBorder.Visibility = Visibility.Collapsed;
        _editingProfile = null;
        _isNewProfile = false;
    }

    private void SaveProfileButton_Click(object sender, RoutedEventArgs e)
    {
        if (string.IsNullOrWhiteSpace(ProfileNameTextBox.Text))
        {
            // Show error
            return;
        }

        var profile = _editingProfile ?? new Profile(Guid.NewGuid().ToString(), ProfileNameTextBox.Text);

        profile.Name = ProfileNameTextBox.Text;
        profile.Description = ProfileDescriptionTextBox.Text;
        profile.Mode = (LightingMode)EditModeComboBox.SelectedItem;
        profile.Algorithm = (ColorAlgorithm)EditAlgorithmComboBox.SelectedItem;
        profile.MonitorId = (EditMonitorComboBox.SelectedItem as MonitorInfo)?.Id ?? 0;
        profile.Intensity = (float)EditIntensitySlider.Value;
        profile.Brightness = (float)EditBrightnessSlider.Value;
        profile.Saturation = (float)EditSaturationSlider.Value;
        profile.TransitionSpeed = (float)EditTransitionSlider.Value;
        profile.Smoothing = (float)EditSmoothingSlider.Value;
        profile.CaptureFps = (uint)EditCaptureFpsComboBox.SelectedItem;
        profile.OutputFps = (uint)EditOutputFpsComboBox.SelectedItem;
        profile.DarkSuppression = (float)EditDarkSuppressionSlider.Value;
        profile.HighlightSuppression = (float)EditHighlightSuppressionSlider.Value;
        profile.SceneChangeThreshold = (float)EditSceneChangeSlider.Value;
        profile.StaticColor = EditStaticColorBrush.Color.ToColorRGB();
        profile.Modified = DateTime.Now;

        if (_isNewProfile)
        {
            ViewModel?.Profiles.Add(profile);
            ViewModel.ActiveProfile = profile;
        }

        ViewModel.SaveConfigurationAsync();
        ProfileEditorBorder.Visibility = Visibility.Collapsed;
        _editingProfile = null;
        _isNewProfile = false;
    }
}

